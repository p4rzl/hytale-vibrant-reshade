#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#include <dirent.h>
#include <errno.h>
#include <pthread.h>
#include <sys/stat.h>
#else
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#ifdef _MSC_VER
#define strdup _strdup
#endif
#endif

#include "vibrant_shader_patcher.h"
#include "vibrant_log.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct PatchRule {
    char name[64];
    int enabled;
    int replace_all;
    char *match;
    char *target;
    char *replace_fn;
    char *replace;
} PatchRule;

typedef struct ShaderRecord {
    unsigned int shader_id;
    uint64_t hash;
    char *original;
    int was_patched;
    int rolled_back;
    const char *role;
} ShaderRecord;

#ifdef _WIN32
static INIT_ONCE g_mu_once = INIT_ONCE_STATIC_INIT;
static CRITICAL_SECTION g_mu_cs;

static BOOL CALLBACK init_mu_cs(PINIT_ONCE once, PVOID param, PVOID *ctx) {
    (void)once; (void)param; (void)ctx;
    InitializeCriticalSection(&g_mu_cs);
    return TRUE;
}

static void patcher_lock(void) {
    InitOnceExecuteOnce(&g_mu_once, init_mu_cs, NULL, NULL);
    EnterCriticalSection(&g_mu_cs);
}

static void patcher_unlock(void) {
    LeaveCriticalSection(&g_mu_cs);
}
#else
static pthread_mutex_t g_mu = PTHREAD_MUTEX_INITIALIZER;
static void patcher_lock(void) { pthread_mutex_lock(&g_mu); }
static void patcher_unlock(void) { pthread_mutex_unlock(&g_mu); }
#endif

static char g_dump_dir[1280];

static PatchRule *g_rules = NULL;
static size_t g_rule_count = 0;

static ShaderRecord *g_records = NULL;
static size_t g_record_count = 0;
static size_t g_record_cap = 0;

static uint64_t *g_dumped_hashes = NULL;
static size_t g_dumped_count = 0;
static size_t g_dumped_cap = 0;

static int g_seen_total = 0;
static int g_patched_total = 0;
static int g_rollback_total = 0;

static uint64_t fnv1a64(const char *s, size_t n) {
    uint64_t h = 14695981039346656037ULL;
    for (size_t i = 0; i < n; i++) {
        h ^= (unsigned char)s[i];
        h *= 1099511628211ULL;
    }
    return h;
}

static const char *detect_role(const char *src) {
    if (!src) return "Unknown";
    if (strstr(src, "__VIBRANT_HARNESS_SHADER__")) return "HarnessTest";
    if (strstr(src, "DeferredShadow")) return "DeferredShadowFS";
    if (strstr(src, "ShadowMap")) return "ShadowMap";
    if (strstr(src, "Deferred")) return "DeferredFS";
    if (strstr(src, "MapChunk")) return "MapChunk";
    if (strstr(src, "Bloom")) return "Bloom";
    if (strstr(src, "LightClustered")) return "LightClustered";
    if (strstr(src, "FXAA")) return "FXAA";
    if (strstr(src, "DepthOfField")) return "DepthOfField";
    if (strstr(src, "Particle")) return "Particle";
    if (strstr(src, "Fog")) return "Fog";
    return "Generic";
}

static char *read_text_file(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return NULL;
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    if (sz < 0 || sz > 2 * 1024 * 1024) {
        fclose(fp);
        return NULL;
    }
    rewind(fp);
    char *buf = malloc((size_t)sz + 1);
    if (!buf) {
        fclose(fp);
        return NULL;
    }
    size_t got = fread(buf, 1, (size_t)sz, fp);
    fclose(fp);
    buf[got] = '\0';
    return buf;
}

static char *unescape_str(const char *in) {
    size_t len = strlen(in);
    char *out = malloc(len + 1);
    if (!out) return NULL;
    size_t j = 0;
    for (size_t i = 0; i < len; i++) {
        if (in[i] == '\\' && i + 1 < len) {
            char nxt = in[i + 1];
            if (nxt == 'n') { out[j++] = '\n'; i++; continue; }
            if (nxt == 't') { out[j++] = '\t'; i++; continue; }
            if (nxt == 'r') { out[j++] = '\r'; i++; continue; }
            if (nxt == '\\') { out[j++] = '\\'; i++; continue; }
        }
        out[j++] = in[i];
    }
    out[j] = '\0';
    return out;
}

static char *trim_inplace(char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) s[--len] = '\0';
    return s;
}

static void mkdir_p(const char *path) {
    char tmp[2048];
    size_t n = strlen(path);
    if (n == 0 || n >= sizeof(tmp)) return;
    memcpy(tmp, path, n + 1);
    size_t start = 1;
#ifdef _WIN32
    if (n >= 2 && tmp[1] == ':') start = 3;
#endif
    for (size_t i = start; i < n; i++) {
        if (tmp[i] == '/' || tmp[i] == '\\') {
            char sep = tmp[i];
            tmp[i] = '\0';
#ifdef _WIN32
            CreateDirectoryA(tmp, NULL);
#else
            if (mkdir(tmp, 0755) != 0 && errno != EEXIST) return;
#endif
            tmp[i] = sep;
        }
    }
#ifdef _WIN32
    CreateDirectoryA(tmp, NULL);
#else
    (void)mkdir(tmp, 0755);
#endif
}

static int already_dumped(uint64_t h) {
    for (size_t i = 0; i < g_dumped_count; i++) {
        if (g_dumped_hashes[i] == h) return 1;
    }
    return 0;
}

static void dump_shader_once(uint64_t h, const char *role, const char *src, size_t len) {
    if (!g_dump_dir[0] || already_dumped(h)) return;
    mkdir_p(g_dump_dir);
    char path[1600];
    snprintf(path, sizeof(path), "%s/%s_%016llx.glsl",
             g_dump_dir, role, (unsigned long long)h);
    FILE *fp = fopen(path, "w");
    if (!fp) return;
    fwrite(src, 1, len, fp);
    fclose(fp);
    if (g_dumped_count == g_dumped_cap) {
        size_t ncap = g_dumped_cap ? g_dumped_cap * 2 : 64;
        uint64_t *tmp = realloc(g_dumped_hashes, ncap * sizeof(*tmp));
        if (!tmp) return;
        g_dumped_hashes = tmp;
        g_dumped_cap = ncap;
    }
    g_dumped_hashes[g_dumped_count++] = h;
}

static void free_rules_locked(void) {
    for (size_t i = 0; i < g_rule_count; i++) {
        free(g_rules[i].match);
        free(g_rules[i].target);
        free(g_rules[i].replace_fn);
        free(g_rules[i].replace);
    }
    free(g_rules);
    g_rules = NULL;
    g_rule_count = 0;
}

static void append_rule_locked(const PatchRule *r) {
    if (!r->name[0] || !r->match || (!r->target && !r->replace_fn) || !r->replace) {
        return;
    }
    PatchRule *tmp = realloc(g_rules, (g_rule_count + 1) * sizeof(*tmp));
    if (!tmp) return;
    g_rules = tmp;
    PatchRule *dst = &g_rules[g_rule_count++];
    snprintf(dst->name, sizeof(dst->name), "%s", r->name);
    dst->enabled = r->enabled;
    dst->replace_all = r->replace_all;
    dst->match = strdup(r->match);
    dst->target = r->target ? strdup(r->target) : NULL;
    dst->replace_fn = r->replace_fn ? strdup(r->replace_fn) : NULL;
    dst->replace = strdup(r->replace);
}

static void load_rules_file_locked(const char *patches_dir, const char *path) {
    FILE *fp = fopen(path, "r");
    if (!fp) return;

    PatchRule cur;
    memset(&cur, 0, sizeof(cur));
    cur.enabled = 1;

    char line[8192];
    while (fgets(line, sizeof(line), fp)) {
        char *s = trim_inplace(line);
        if (*s == '\0' || *s == '#' || *s == ';') continue;
        if (*s == '[') {
            append_rule_locked(&cur);
            free(cur.match); free(cur.target); free(cur.replace_fn); free(cur.replace);
            memset(&cur, 0, sizeof(cur));
            cur.enabled = 1;
            char *end = strchr(s, ']');
            if (end) {
                *end = '\0';
                snprintf(cur.name, sizeof(cur.name), "%s", trim_inplace(s + 1));
            }
            continue;
        }
        char *eq = strchr(s, '=');
        if (!eq) continue;
        *eq = '\0';
        char *key = trim_inplace(s);
        char *val = trim_inplace(eq + 1);
        if (strcmp(key, "enabled") == 0) {
            cur.enabled = atoi(val) != 0;
        } else if (strcmp(key, "replace_all") == 0) {
            cur.replace_all = atoi(val) != 0;
        } else if (strcmp(key, "match") == 0) {
            free(cur.match);
            cur.match = unescape_str(val);
        } else if (strcmp(key, "target") == 0) {
            free(cur.target);
            cur.target = unescape_str(val);
        } else if (strcmp(key, "target_file") == 0) {
            char fp2[1800];
            snprintf(fp2, sizeof(fp2), "%s/%s", patches_dir, val);
            char *txt = read_text_file(fp2);
            if (txt) { free(cur.target); cur.target = txt; }
            else vibrant_log("WARN", "Rule '%s' missing target_file: %s", cur.name, fp2);
        } else if (strcmp(key, "replace_fn") == 0) {
            free(cur.replace_fn);
            cur.replace_fn = unescape_str(val);
        } else if (strcmp(key, "replace") == 0) {
            free(cur.replace);
            cur.replace = unescape_str(val);
        } else if (strcmp(key, "replace_file") == 0) {
            char fp2[1800];
            snprintf(fp2, sizeof(fp2), "%s/%s", patches_dir, val);
            char *txt = read_text_file(fp2);
            if (txt) { free(cur.replace); cur.replace = txt; }
            else vibrant_log("WARN", "Rule '%s' missing replace_file: %s", cur.name, fp2);
        }
    }
    append_rule_locked(&cur);
    free(cur.match); free(cur.target); free(cur.replace_fn); free(cur.replace);
    fclose(fp);
}

/* Replace the entire brace-balanced body of a GLSL function signature.
 * Skips comments (// and block comments) and avoids touching shader code outside the target. */
static char *replace_function_body(const char *src, const char *sig, const char *new_body) {
    const char *hit = strstr(src, sig);
    if (!hit) return NULL;
    const char *p = hit + strlen(sig);
    while (*p && isspace((unsigned char)*p)) p++;
    if (*p != '{') return NULL; /* Skip forward declarations ending in ';' */

    const char *open_brace = p;
    int depth = 1;
    p++;
    while (*p && depth > 0) {
        if (p[0] == '/' && p[1] == '/') {
            p += 2;
            while (*p && *p != '\n') p++;
            continue;
        }
        if (p[0] == '/' && p[1] == '*') {
            p += 2;
            while (*p && !(p[0] == '*' && p[1] == '/')) p++;
            if (*p) p += 2;
            continue;
        }
        if (*p == '{') depth++;
        else if (*p == '}') depth--;
        p++;
    }
    if (depth != 0) return NULL;

    size_t prefix = (size_t)((open_brace + 1) - src);
    size_t tail_start = (size_t)((p - 1) - src); /* Keep closing '}' */
    size_t tail_len = strlen(src + tail_start);
    size_t rlen = strlen(new_body);
    char *out = malloc(prefix + rlen + tail_len + 1);
    if (!out) return NULL;
    memcpy(out, src, prefix);
    memcpy(out + prefix, new_body, rlen);
    memcpy(out + prefix + rlen, src + tail_start, tail_len + 1);
    return out;
}

static char *replace_occurrences(const char *src, const char *target, const char *repl, int all) {
    size_t tlen = strlen(target);
    if (tlen == 0) return NULL;
    const char *first = strstr(src, target);
    if (!first) return NULL;

    size_t slen = strlen(src);
    size_t rlen = strlen(repl);

    size_t count = 0;
    if (all) {
        const char *p = src;
        while ((p = strstr(p, target)) != NULL) {
            count++;
            p += tlen;
        }
    } else {
        count = 1;
    }

    size_t new_len = (rlen >= tlen)
        ? (slen + count * (rlen - tlen))
        : (slen - count * (tlen - rlen));
    char *out = malloc(new_len + 1);
    if (!out) return NULL;

    const char *cur = src;
    char *dst = out;
    size_t done = 0;
    while (done < count) {
        const char *hit = strstr(cur, target);
        if (!hit) break;
        size_t chunk = (size_t)(hit - cur);
        memcpy(dst, cur, chunk);
        dst += chunk;
        memcpy(dst, repl, rlen);
        dst += rlen;
        cur = hit + tlen;
        done++;
    }
    size_t tail = strlen(cur);
    memcpy(dst, cur, tail + 1);
    return out;
}

static void record_shader_locked(unsigned int shader_id, uint64_t hash, const char *role,
                                 const char *orig_src, int was_patched) {
    for (size_t i = 0; i < g_record_count; i++) {
        if (g_records[i].shader_id == shader_id) {
            free(g_records[i].original);
            g_records[i].hash = hash;
            g_records[i].role = role;
            g_records[i].original = strdup(orig_src);
            g_records[i].was_patched = was_patched;
            g_records[i].rolled_back = 0;
            return;
        }
    }
    if (g_record_count == g_record_cap) {
        size_t ncap = g_record_cap ? g_record_cap * 2 : 64;
        ShaderRecord *tmp = realloc(g_records, ncap * sizeof(*tmp));
        if (!tmp) return;
        g_records = tmp;
        g_record_cap = ncap;
    }
    ShaderRecord *r = &g_records[g_record_count++];
    r->shader_id = shader_id;
    r->hash = hash;
    r->role = role;
    r->original = strdup(orig_src);
    r->was_patched = was_patched;
    r->rolled_back = 0;
}

void vibrant_patcher_init(const char *dump_dir) {
    patcher_lock();
    if (dump_dir && dump_dir[0]) {
        snprintf(g_dump_dir, sizeof(g_dump_dir), "%s", dump_dir);
    } else {
        g_dump_dir[0] = '\0';
    }
    patcher_unlock();
}

void vibrant_patcher_shutdown(void) {
    patcher_lock();
    free_rules_locked();
    for (size_t i = 0; i < g_record_count; i++) {
        free(g_records[i].original);
    }
    free(g_records);
    g_records = NULL;
    g_record_count = 0;
    g_record_cap = 0;
    free(g_dumped_hashes);
    g_dumped_hashes = NULL;
    g_dumped_count = 0;
    g_dumped_cap = 0;
    patcher_unlock();
}

void vibrant_patcher_clear_rules(void) {
    patcher_lock();
    free_rules_locked();
    patcher_unlock();
}

int vibrant_patcher_load_rules_dir(const char *patches_dir) {
    if (!patches_dir || !patches_dir[0]) return 0;

#ifdef _WIN32
    char pattern[1600];
    snprintf(pattern, sizeof(pattern), "%s\\*.rules", patches_dir);
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;

    patcher_lock();
    free_rules_locked();
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        char fp[1600];
        snprintf(fp, sizeof(fp), "%s\\%s", patches_dir, fd.cFileName);
        load_rules_file_locked(patches_dir, fp);
    } while (FindNextFileA(h, &fd));
    int count = (int)g_rule_count;
    patcher_unlock();
    FindClose(h);
#else
    DIR *dir = opendir(patches_dir);
    if (!dir) return 0;

    patcher_lock();
    free_rules_locked();
    struct dirent *ent;
    while ((ent = readdir(dir)) != NULL) {
        size_t n = strlen(ent->d_name);
        if (n < 7 || strcmp(ent->d_name + n - 6, ".rules") != 0) continue;
        char fp[1600];
        snprintf(fp, sizeof(fp), "%s/%s", patches_dir, ent->d_name);
        load_rules_file_locked(patches_dir, fp);
    }
    int count = (int)g_rule_count;
    patcher_unlock();
    closedir(dir);
#endif

    vibrant_log("INFO", "Loaded %d shader patch rule(s) from %s", count, patches_dir);
    return count;
}

char *vibrant_patcher_process(unsigned int shader_id,
                              const char *orig_src,
                              int dump_enabled,
                              int patches_enabled) {
    if (!orig_src) return NULL;
    size_t len = strlen(orig_src);
    uint64_t hash = fnv1a64(orig_src, len);
    const char *role = detect_role(orig_src);

    patcher_lock();
    g_seen_total++;
    if (dump_enabled) {
        dump_shader_once(hash, role, orig_src, len);
    }

    char *working = NULL;
    int applied_any = 0;
    if (patches_enabled && g_rule_count > 0) {
        for (size_t i = 0; i < g_rule_count; i++) {
            const PatchRule *rule = &g_rules[i];
            if (!rule->enabled) continue;
            const char *cur = working ? working : orig_src;
            if (!strstr(cur, rule->match)) continue;
            char *next = NULL;
            if (rule->replace_fn) {
                next = replace_function_body(cur, rule->replace_fn, rule->replace);
            } else if (rule->target) {
                next = replace_occurrences(cur, rule->target, rule->replace, rule->replace_all);
            }
            if (next) {
                free(working);
                working = next;
                applied_any = 1;
                vibrant_log("INFO", "Applied patch rule '%s' to %s (%016llx)",
                            rule->name, role, (unsigned long long)hash);
            }
        }
    }

    if (applied_any) {
        g_patched_total++;
    }
    record_shader_locked(shader_id, hash, role, orig_src, applied_any);
    patcher_unlock();
    return working;
}

char *vibrant_patcher_dup_original(unsigned int shader_id, int *out_was_patched) {
    char *res = NULL;
    patcher_lock();
    for (size_t i = 0; i < g_record_count; i++) {
        if (g_records[i].shader_id == shader_id) {
            if (out_was_patched) *out_was_patched = g_records[i].was_patched && !g_records[i].rolled_back;
            if (g_records[i].original) res = strdup(g_records[i].original);
            break;
        }
    }
    patcher_unlock();
    return res;
}

void vibrant_patcher_mark_rollback(unsigned int shader_id) {
    patcher_lock();
    for (size_t i = 0; i < g_record_count; i++) {
        if (g_records[i].shader_id == shader_id && !g_records[i].rolled_back) {
            g_records[i].rolled_back = 1;
            g_rollback_total++;
            break;
        }
    }
    patcher_unlock();
}

void vibrant_patcher_remove_shader(unsigned int shader_id) {
    patcher_lock();
    for (size_t i = 0; i < g_record_count; i++) {
        if (g_records[i].shader_id == shader_id) {
            free(g_records[i].original);
            g_records[i] = g_records[--g_record_count];
            break;
        }
    }
    patcher_unlock();
}

int vibrant_patcher_rule_count(void) {
    patcher_lock();
    int c = (int)g_rule_count;
    patcher_unlock();
    return c;
}

int vibrant_patcher_seen_count(void) {
    patcher_lock();
    int c = g_seen_total;
    patcher_unlock();
    return c;
}

int vibrant_patcher_dumped_count(void) {
    patcher_lock();
    int c = (int)g_dumped_count;
    patcher_unlock();
    return c;
}

int vibrant_patcher_patched_count(void) {
    patcher_lock();
    int c = g_patched_total;
    patcher_unlock();
    return c;
}

int vibrant_patcher_rollback_count(void) {
    patcher_lock();
    int c = g_rollback_total;
    patcher_unlock();
    return c;
}
