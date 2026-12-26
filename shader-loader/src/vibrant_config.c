#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#else
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#endif

#include "vibrant_config.h"
#include "vibrant_log.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static int get_file_mtime(const char *path, time_t *out_mtime) {
#ifdef _WIN32
    struct _stat st;
    if (_stat(path, &st) != 0) return 0;
#else
    struct stat st;
    if (stat(path, &st) != 0) return 0;
#endif
    *out_mtime = st.st_mtime;
    return 1;
}

static char *trim(char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) {
        s[--len] = '\0';
    }
    return s;
}

static float clampf(float v, float lo, float hi) {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

void vibrant_config_set_defaults(VibrantConfig *cfg) {
    memset(cfg, 0, sizeof(*cfg));
    cfg->enabled = 1;
    snprintf(cfg->preset, sizeof(cfg->preset), "vibrant");
    cfg->dump_shaders = 0;
    cfg->enable_patches = 1;
    cfg->swap_post = 0;
    cfg->use_fp16 = 1;

    cfg->adaptive_quality = 1;
    cfg->target_frame_ms = 16.6f;
    cfg->log_frametimes = 0;
    cfg->gpu_timers = 1;

    cfg->tonemap_strength = 0.55f;
    cfg->exposure = 1.03f;
    cfg->contrast = 1.04f;
    cfg->vibrance = 0.24f;
    cfg->saturation = 1.02f;
    cfg->warm_highlights = 0.11f;
    cfg->cool_shadows = 0.07f;
    cfg->bloom_enabled = 1;
    cfg->bloom_strength = 0.14f;
    cfg->bloom_threshold = 0.80f;
    cfg->sharpness = 0.30f;
    cfg->micro_contrast = 0.16f;
    cfg->shadow_depth = 0.12f;
    cfg->vignette = 0.06f;
    cfg->dither = 1.0f;

    snprintf(cfg->key_reload, sizeof(cfg->key_reload), "F6");
    snprintf(cfg->key_cycle_preset, sizeof(cfg->key_cycle_preset), "F7");
    snprintf(cfg->key_toggle, sizeof(cfg->key_toggle), "F8");
    snprintf(cfg->key_log_stats, sizeof(cfg->key_log_stats), "F9");
}

void vibrant_config_apply_preset(VibrantConfig *cfg, const char *preset_name) {
    if (!preset_name) return;
    if (strcmp(preset_name, "performance") == 0) {
        snprintf(cfg->preset, sizeof(cfg->preset), "performance");
        cfg->use_fp16 = 0;
        cfg->bloom_enabled = 0;
        cfg->bloom_strength = 0.0f;
        cfg->bloom_threshold = 0.85f;
        cfg->vibrance = 0.18f;
        cfg->saturation = 1.01f;
        cfg->exposure = 1.02f;
        cfg->contrast = 1.03f;
        cfg->tonemap_strength = 0.45f;
        cfg->warm_highlights = 0.08f;
        cfg->cool_shadows = 0.05f;
        cfg->sharpness = 0.25f;
        cfg->micro_contrast = 0.10f;
        cfg->shadow_depth = 0.08f;
        cfg->vignette = 0.04f;
        cfg->dither = 1.0f;
    } else if (strcmp(preset_name, "ultra") == 0) {
        snprintf(cfg->preset, sizeof(cfg->preset), "ultra");
        cfg->use_fp16 = 1;
        cfg->bloom_enabled = 1;
        cfg->bloom_strength = 0.22f;
        cfg->bloom_threshold = 0.74f;
        cfg->vibrance = 0.34f;
        cfg->saturation = 1.05f;
        cfg->exposure = 1.05f;
        cfg->contrast = 1.06f;
        cfg->tonemap_strength = 0.65f;
        cfg->warm_highlights = 0.15f;
        cfg->cool_shadows = 0.10f;
        cfg->sharpness = 0.38f;
        cfg->micro_contrast = 0.24f;
        cfg->shadow_depth = 0.18f;
        cfg->vignette = 0.08f;
        cfg->dither = 1.0f;
    } else {
        snprintf(cfg->preset, sizeof(cfg->preset), "vibrant");
        cfg->use_fp16 = 1;
        cfg->bloom_enabled = 1;
        cfg->bloom_strength = 0.14f;
        cfg->bloom_threshold = 0.80f;
        cfg->vibrance = 0.24f;
        cfg->saturation = 1.02f;
        cfg->exposure = 1.03f;
        cfg->contrast = 1.04f;
        cfg->tonemap_strength = 0.55f;
        cfg->warm_highlights = 0.11f;
        cfg->cool_shadows = 0.07f;
        cfg->sharpness = 0.30f;
        cfg->micro_contrast = 0.16f;
        cfg->shadow_depth = 0.12f;
        cfg->vignette = 0.06f;
        cfg->dither = 1.0f;
    }
}

void vibrant_config_cycle_preset(VibrantConfig *cfg) {
    if (strcmp(cfg->preset, "performance") == 0) {
        vibrant_config_apply_preset(cfg, "vibrant");
    } else if (strcmp(cfg->preset, "vibrant") == 0) {
        vibrant_config_apply_preset(cfg, "ultra");
    } else {
        vibrant_config_apply_preset(cfg, "performance");
    }
}

int vibrant_config_load(VibrantConfig *cfg, const char *ini_path) {
    vibrant_config_set_defaults(cfg);
    if (!ini_path || !ini_path[0]) {
        return 0;
    }
    snprintf(cfg->path, sizeof(cfg->path), "%s", ini_path);
    get_file_mtime(ini_path, &cfg->last_mtime);

    FILE *fp = fopen(ini_path, "r");
    if (!fp) {
        vibrant_log("WARN", "config.ini not found at %s (using defaults)", ini_path);
        return 0;
    }

    char line[512];
    char section[64] = "";
    while (fgets(line, sizeof(line), fp)) {
        char *s = trim(line);
        if (*s == '\0' || *s == '#' || *s == ';') continue;
        if (*s == '[') {
            char *end = strchr(s, ']');
            if (end) {
                *end = '\0';
                snprintf(section, sizeof(section), "%s", trim(s + 1));
            }
            continue;
        }
        char *eq = strchr(s, '=');
        if (!eq) continue;
        *eq = '\0';
        char *key = trim(s);
        char *val = trim(eq + 1);

        if (strcmp(section, "general") == 0) {
            if (strcmp(key, "enabled") == 0) cfg->enabled = atoi(val) != 0;
            else if (strcmp(key, "preset") == 0) vibrant_config_apply_preset(cfg, val);
            else if (strcmp(key, "dump_shaders") == 0) cfg->dump_shaders = atoi(val) != 0;
            else if (strcmp(key, "enable_patches") == 0) cfg->enable_patches = atoi(val) != 0;
            else if (strcmp(key, "swap_post") == 0) cfg->swap_post = atoi(val) != 0;
            else if (strcmp(key, "use_fp16") == 0) cfg->use_fp16 = atoi(val) != 0;
        } else if (strcmp(section, "performance") == 0) {
            if (strcmp(key, "adaptive_quality") == 0) cfg->adaptive_quality = atoi(val) != 0;
            else if (strcmp(key, "target_frame_ms") == 0) cfg->target_frame_ms = clampf((float)atof(val), 4.0f, 50.0f);
            else if (strcmp(key, "log_frametimes") == 0) cfg->log_frametimes = atoi(val) != 0;
            else if (strcmp(key, "gpu_timers") == 0) cfg->gpu_timers = atoi(val) != 0;
        } else if (strcmp(section, "visuals") == 0) {
            if (strcmp(key, "tonemap_strength") == 0) cfg->tonemap_strength = clampf((float)atof(val), 0.0f, 1.0f);
            else if (strcmp(key, "exposure") == 0) cfg->exposure = clampf((float)atof(val), 0.25f, 3.0f);
            else if (strcmp(key, "contrast") == 0) cfg->contrast = clampf((float)atof(val), 0.5f, 2.0f);
            else if (strcmp(key, "vibrance") == 0) cfg->vibrance = clampf((float)atof(val), -1.0f, 1.5f);
            else if (strcmp(key, "saturation") == 0) cfg->saturation = clampf((float)atof(val), 0.0f, 2.0f);
            else if (strcmp(key, "warm_highlights") == 0) cfg->warm_highlights = clampf((float)atof(val), 0.0f, 1.0f);
            else if (strcmp(key, "cool_shadows") == 0) cfg->cool_shadows = clampf((float)atof(val), 0.0f, 1.0f);
            else if (strcmp(key, "bloom_enabled") == 0) cfg->bloom_enabled = atoi(val) != 0;
            else if (strcmp(key, "bloom_strength") == 0) cfg->bloom_strength = clampf((float)atof(val), 0.0f, 1.5f);
            else if (strcmp(key, "bloom_threshold") == 0) cfg->bloom_threshold = clampf((float)atof(val), 0.1f, 3.0f);
            else if (strcmp(key, "sharpness") == 0) cfg->sharpness = clampf((float)atof(val), 0.0f, 1.5f);
            else if (strcmp(key, "micro_contrast") == 0) cfg->micro_contrast = clampf((float)atof(val), 0.0f, 1.0f);
            else if (strcmp(key, "shadow_depth") == 0) cfg->shadow_depth = clampf((float)atof(val), 0.0f, 0.8f);
            else if (strcmp(key, "vignette") == 0) cfg->vignette = clampf((float)atof(val), 0.0f, 0.8f);
            else if (strcmp(key, "dither") == 0) cfg->dither = clampf((float)atof(val), 0.0f, 2.0f);
        } else if (strcmp(section, "hotkeys") == 0) {
            if (strcmp(key, "reload") == 0) snprintf(cfg->key_reload, sizeof(cfg->key_reload), "%s", val);
            else if (strcmp(key, "cycle_preset") == 0) snprintf(cfg->key_cycle_preset, sizeof(cfg->key_cycle_preset), "%s", val);
            else if (strcmp(key, "toggle") == 0) snprintf(cfg->key_toggle, sizeof(cfg->key_toggle), "%s", val);
            else if (strcmp(key, "log_stats") == 0) snprintf(cfg->key_log_stats, sizeof(cfg->key_log_stats), "%s", val);
        }
    }
    fclose(fp);
    return 1;
}

int vibrant_config_reload_if_changed(VibrantConfig *cfg) {
    if (!cfg->path[0]) return 0;
    time_t cur_mtime = 0;
    if (!get_file_mtime(cfg->path, &cur_mtime)) return 0;
    if (cur_mtime == cfg->last_mtime) return 0;
    VibrantConfig fresh;
    if (vibrant_config_load(&fresh, cfg->path)) {
        *cfg = fresh;
        vibrant_log("INFO", "Hot-reloaded config.ini (preset=%s, enabled=%d)", cfg->preset, cfg->enabled);
        return 1;
    }
    return 0;
}
