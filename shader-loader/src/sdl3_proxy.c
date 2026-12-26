#ifndef _WIN32
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <pthread.h>
#include <sys/stat.h>
#include <time.h>
#else
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include "gen_sdl3_count.h"
#include "vibrant_config.h"
#include "vibrant_gl.h"
#include "vibrant_log.h"
#include "vibrant_shader_patcher.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define VV_EXPORT __declspec(dllexport)
#define VV_PATH_SEP "\\"
#else
#define VV_EXPORT __attribute__((visibility("default")))
#define VV_PATH_SEP "/"
extern void *g_vibrant_sdl_ptrs[VIBRANT_SDL_SYM_COUNT];
extern const char *const g_vibrant_sdl_names[VIBRANT_SDL_SYM_COUNT];
#endif

/* Minimal opaque SDL3 typedefs (ABI-identical to SDL3). */
typedef struct SDL_Window SDL_Window;
typedef struct SDL_GLContextState *SDL_GLContext;
typedef void (*SDL_FunctionPointer)(void);

typedef SDL_GLContext (*PFN_SDL_GL_CreateContext)(SDL_Window *);
typedef bool (*PFN_SDL_GL_MakeCurrent)(SDL_Window *, SDL_GLContext);
typedef SDL_FunctionPointer (*PFN_SDL_GL_GetProcAddress)(const char *);
typedef bool (*PFN_SDL_GL_SwapWindow)(SDL_Window *);
typedef bool (*PFN_SDL_GetWindowSizeInPixels)(SDL_Window *, int *, int *);
typedef const bool *(*PFN_SDL_GetKeyboardState)(int *);
typedef int (*PFN_SDL_GetScancodeFromName)(const char *);

#ifdef _WIN32
static INIT_ONCE g_init_once = INIT_ONCE_STATIC_INIT;
static HMODULE g_self_module = NULL;
static HMODULE g_real_sdl = NULL;
static LARGE_INTEGER g_qpc_freq;
static LARGE_INTEGER g_last_qpc;
#else
static pthread_once_t g_init_once = PTHREAD_ONCE_INIT;
static void *g_real_sdl = NULL;
static struct timespec g_last_swap_ts;
#endif

static PFN_SDL_GL_CreateContext g_real_CreateContext = NULL;
static PFN_SDL_GL_MakeCurrent g_real_MakeCurrent = NULL;
static PFN_SDL_GL_GetProcAddress g_real_GetProcAddress = NULL;
static PFN_SDL_GL_SwapWindow g_real_SwapWindow = NULL;
static PFN_SDL_GetWindowSizeInPixels g_real_GetWindowSizeInPixels = NULL;
static PFN_SDL_GetKeyboardState g_real_GetKeyboardState = NULL;
static PFN_SDL_GetScancodeFromName g_real_GetScancodeFromName = NULL;

static VibrantConfig g_cfg;
static char g_client_dir[1024];
static char g_pack_dir[1280];
static char g_dump_dir[1280];

static int g_have_last_swap = 0;
static unsigned long long g_swap_count = 0;
static int g_prev_keys[4];

static void mkdir_p_simple(const char *path) {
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

static void strip_filename(char *path) {
    char *last_slash = strrchr(path, '/');
    char *last_bslash = strrchr(path, '\\');
    char *cut = last_slash;
    if (!cut || (last_bslash && last_bslash > cut)) cut = last_bslash;
    if (cut) *cut = '\0';
    else snprintf(path, 1024, ".");
}

#ifndef _WIN32
static void vibrant_proxy_anchor(void) {}
#endif

static void init_paths(void) {
#ifdef _WIN32
    DWORD len = GetModuleFileNameA(g_self_module, g_client_dir, (DWORD)sizeof(g_client_dir));
    if (len > 0 && len < sizeof(g_client_dir)) {
        strip_filename(g_client_dir);
    } else {
        snprintf(g_client_dir, sizeof(g_client_dir), ".");
    }
    QueryPerformanceFrequency(&g_qpc_freq);
#else
    Dl_info info;
    if (dladdr((void *)&vibrant_proxy_anchor, &info) && info.dli_fname) {
        snprintf(g_client_dir, sizeof(g_client_dir), "%s", info.dli_fname);
        strip_filename(g_client_dir);
    } else {
        snprintf(g_client_dir, sizeof(g_client_dir), ".");
    }
#endif

    const char *env_pack = getenv("VIBRANT_PACK_DIR");
    if (env_pack && env_pack[0]) {
        snprintf(g_pack_dir, sizeof(g_pack_dir), "%s", env_pack);
    } else {
        snprintf(g_pack_dir, sizeof(g_pack_dir), "%s" VV_PATH_SEP ".vibrant" VV_PATH_SEP "shaderpack", g_client_dir);
    }

    char vibrant_root[1100];
    snprintf(vibrant_root, sizeof(vibrant_root), "%s" VV_PATH_SEP ".vibrant", g_client_dir);
    mkdir_p_simple(vibrant_root);

    snprintf(g_dump_dir, sizeof(g_dump_dir), "%s" VV_PATH_SEP "shader_dump", vibrant_root);

    const char *env_log = getenv("VIBRANT_LOG_PATH");
    char log_path[1400], csv_path[1400];
    if (env_log && env_log[0]) {
        snprintf(log_path, sizeof(log_path), "%s", env_log);
    } else {
        snprintf(log_path, sizeof(log_path), "%s" VV_PATH_SEP "vibrant.log", vibrant_root);
    }
    snprintf(csv_path, sizeof(csv_path), "%s" VV_PATH_SEP "frametimes.csv", vibrant_root);

    vibrant_log_init(log_path, csv_path);
    vibrant_gl_set_paths(g_pack_dir, g_dump_dir);

    char ini_path[1400];
    snprintf(ini_path, sizeof(ini_path), "%s" VV_PATH_SEP "config.ini", g_pack_dir);
    vibrant_config_load(&g_cfg, ini_path);

    vibrant_log("INFO", "Vibrant Visuals SDL3 proxy initialized (pack=%s, preset=%s, enabled=%d)",
                g_pack_dir, g_cfg.preset, g_cfg.enabled);
}

static void init_real_sdl(void) {
    init_paths();

    const char *env_real = getenv("VIBRANT_REAL_SDL3");
    char real_path[1400];
#ifdef _WIN32
    if (env_real && env_real[0]) {
        snprintf(real_path, sizeof(real_path), "%s", env_real);
    } else {
#ifdef VIBRANT_WIN_BACKUP_DLL
        snprintf(real_path, sizeof(real_path), "%s\\%s", g_client_dir, VIBRANT_WIN_BACKUP_DLL);
#else
        snprintf(real_path, sizeof(real_path), "%s\\SDL3_original.dll", g_client_dir);
#endif
    }

    g_real_sdl = LoadLibraryA(real_path);
    if (!g_real_sdl) {
        vibrant_log("ERROR", "Failed to LoadLibrary original SDL3 '%s' (err=%lu)",
                    real_path, (unsigned long)GetLastError());
        return;
    }

    g_real_CreateContext = (PFN_SDL_GL_CreateContext)(void *)GetProcAddress(g_real_sdl, "SDL_GL_CreateContext");
    g_real_MakeCurrent = (PFN_SDL_GL_MakeCurrent)(void *)GetProcAddress(g_real_sdl, "SDL_GL_MakeCurrent");
    g_real_GetProcAddress = (PFN_SDL_GL_GetProcAddress)(void *)GetProcAddress(g_real_sdl, "SDL_GL_GetProcAddress");
    g_real_SwapWindow = (PFN_SDL_GL_SwapWindow)(void *)GetProcAddress(g_real_sdl, "SDL_GL_SwapWindow");
    g_real_GetWindowSizeInPixels =
        (PFN_SDL_GetWindowSizeInPixels)(void *)GetProcAddress(g_real_sdl, "SDL_GetWindowSizeInPixels");
    g_real_GetKeyboardState =
        (PFN_SDL_GetKeyboardState)(void *)GetProcAddress(g_real_sdl, "SDL_GetKeyboardState");
    g_real_GetScancodeFromName =
        (PFN_SDL_GetScancodeFromName)(void *)GetProcAddress(g_real_sdl, "SDL_GetScancodeFromName");

    vibrant_log("INFO", "Loaded real Windows SDL3 from %s (PE export forwarders active)", real_path);
#else
    if (env_real && env_real[0]) {
        snprintf(real_path, sizeof(real_path), "%s", env_real);
    } else {
        snprintf(real_path, sizeof(real_path), "%s/libSDL3.vibrant-original.so", g_client_dir);
    }

    g_real_sdl = dlopen(real_path, RTLD_NOW | RTLD_LOCAL);
    if (!g_real_sdl) {
        vibrant_log("ERROR", "Failed to dlopen original SDL3 '%s': %s", real_path, dlerror());
        return;
    }

    int missing = 0;
    for (int i = 0; i < VIBRANT_SDL_SYM_COUNT; i++) {
        void *fn = dlsym(g_real_sdl, g_vibrant_sdl_names[i]);
        g_vibrant_sdl_ptrs[i] = fn;
        if (!fn) missing++;
    }

    g_real_CreateContext = (PFN_SDL_GL_CreateContext)dlsym(g_real_sdl, "SDL_GL_CreateContext");
    g_real_MakeCurrent = (PFN_SDL_GL_MakeCurrent)dlsym(g_real_sdl, "SDL_GL_MakeCurrent");
    g_real_GetProcAddress = (PFN_SDL_GL_GetProcAddress)dlsym(g_real_sdl, "SDL_GL_GetProcAddress");
    g_real_SwapWindow = (PFN_SDL_GL_SwapWindow)dlsym(g_real_sdl, "SDL_GL_SwapWindow");
    g_real_GetWindowSizeInPixels =
        (PFN_SDL_GetWindowSizeInPixels)dlsym(g_real_sdl, "SDL_GetWindowSizeInPixels");
    g_real_GetKeyboardState =
        (PFN_SDL_GetKeyboardState)dlsym(g_real_sdl, "SDL_GetKeyboardState");
    g_real_GetScancodeFromName =
        (PFN_SDL_GetScancodeFromName)dlsym(g_real_sdl, "SDL_GetScancodeFromName");

    vibrant_log("INFO", "Loaded real SDL3 from %s (%d stubs, %d unresolved)",
                real_path, VIBRANT_SDL_SYM_COUNT, missing);
#endif
}

#ifdef _WIN32
static BOOL CALLBACK init_real_sdl_once_cb(PINIT_ONCE once, PVOID param, PVOID *ctx) {
    (void)once; (void)param; (void)ctx;
    init_real_sdl();
    return TRUE;
}

static void ensure_initialized(void) {
    InitOnceExecuteOnce(&g_init_once, init_real_sdl_once_cb, NULL, NULL);
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpReserved) {
    if (fdwReason == DLL_PROCESS_ATTACH) {
        g_self_module = hinstDLL;
        DisableThreadLibraryCalls(hinstDLL);
    } else if (fdwReason == DLL_PROCESS_DETACH && lpReserved == NULL) {
        vibrant_log("INFO", "Shutting down Vibrant Visuals SDL3 proxy.");
        vibrant_log_close();
    }
    return TRUE;
}
#else
static void ensure_initialized(void) {
    pthread_once(&g_init_once, init_real_sdl);
}

__attribute__((constructor(101)))
static void vibrant_ctor(void) {
    ensure_initialized();
}

__attribute__((destructor))
static void vibrant_dtor(void) {
    vibrant_log("INFO", "Shutting down Vibrant Visuals SDL3 proxy.");
    vibrant_log_close();
}
#endif

static void *raw_gl_get_proc(const char *name) {
    return g_real_GetProcAddress ? (void *)g_real_GetProcAddress(name) : NULL;
}

static int key_edge(const bool *keys, int numkeys, const char *name, int slot) {
    if (!keys || !g_real_GetScancodeFromName || !name || !name[0]) return 0;
    int sc = g_real_GetScancodeFromName(name);
    if (sc <= 0 || sc >= numkeys) return 0;
    int down = keys[sc] ? 1 : 0;
    int pressed = down && !g_prev_keys[slot];
    g_prev_keys[slot] = down;
    return pressed;
}

static void poll_hotkeys(double cpu_ms) {
    if (!g_real_GetKeyboardState) return;
    int numkeys = 0;
    const bool *keys = g_real_GetKeyboardState(&numkeys);
    if (!keys || numkeys <= 0) return;

    if (key_edge(keys, numkeys, g_cfg.key_reload, 0)) {
        vibrant_config_load(&g_cfg, g_cfg.path);
        vibrant_gl_reload_shaders(&g_cfg);
        vibrant_log("INFO", "Manual reload (%s): preset=%s enabled=%d",
                    g_cfg.key_reload, g_cfg.preset, g_cfg.enabled);
    }
    if (key_edge(keys, numkeys, g_cfg.key_cycle_preset, 1)) {
        vibrant_config_cycle_preset(&g_cfg);
        vibrant_log("INFO", "Switched preset (%s) -> %s", g_cfg.key_cycle_preset, g_cfg.preset);
    }
    if (key_edge(keys, numkeys, g_cfg.key_toggle, 2)) {
        g_cfg.enabled = !g_cfg.enabled;
        vibrant_log("INFO", "Toggled Vibrant Visuals (%s) -> %s",
                    g_cfg.key_toggle, g_cfg.enabled ? "ON" : "OFF");
    }
    if (key_edge(keys, numkeys, g_cfg.key_log_stats, 3)) {
        double fps = (cpu_ms > 0.01) ? (1000.0 / cpu_ms) : 0.0;
        vibrant_log("INFO",
                    "Stats: fps~%.1f cpu=%.2fms gpu_pass=%.3fms qscale=%.2f preset=%s enabled=%d "
                    "seen=%d dumped=%d rules=%d patched=%d rollbacks=%d",
                    fps, cpu_ms, vibrant_gl_get_last_gpu_ms(), vibrant_gl_get_quality_scale(),
                    g_cfg.preset, g_cfg.enabled,
                    vibrant_patcher_seen_count(), vibrant_patcher_dumped_count(),
                    vibrant_patcher_rule_count(), vibrant_patcher_patched_count(),
                    vibrant_patcher_rollback_count());
    }
}

VV_EXPORT SDL_GLContext SDL_GL_CreateContext(SDL_Window *window) {
    ensure_initialized();
    if (!g_real_CreateContext) return NULL;
    SDL_GLContext ctx = g_real_CreateContext(window);
    if (ctx) {
        vibrant_gl_init_context(raw_gl_get_proc, &g_cfg);
    }
    return ctx;
}

VV_EXPORT bool SDL_GL_MakeCurrent(SDL_Window *window, SDL_GLContext context) {
    ensure_initialized();
    if (!g_real_MakeCurrent) return false;
    bool ok = g_real_MakeCurrent(window, context);
    if (ok && context) {
        vibrant_gl_init_context(raw_gl_get_proc, &g_cfg);
    } else if (ok && !context) {
        vibrant_gl_shutdown();
    }
    return ok;
}

VV_EXPORT SDL_FunctionPointer SDL_GL_GetProcAddress(const char *proc) {
    ensure_initialized();
    if (!g_real_GetProcAddress) return NULL;
    SDL_FunctionPointer real_fn = g_real_GetProcAddress(proc);
    return (SDL_FunctionPointer)vibrant_gl_intercept_proc(proc, (void *)real_fn);
}

VV_EXPORT bool SDL_GL_SwapWindow(SDL_Window *window) {
    ensure_initialized();
    if (!g_real_SwapWindow) return false;

    double cpu_ms = 16.6;
#ifdef _WIN32
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    if (g_have_last_swap && g_qpc_freq.QuadPart > 0) {
        cpu_ms = (double)(now.QuadPart - g_last_qpc.QuadPart) * 1000.0 / (double)g_qpc_freq.QuadPart;
    }
    g_last_qpc = now;
#else
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    if (g_have_last_swap) {
        cpu_ms = (double)(now.tv_sec - g_last_swap_ts.tv_sec) * 1000.0 +
                 (double)(now.tv_nsec - g_last_swap_ts.tv_nsec) / 1e6;
    }
    g_last_swap_ts = now;
#endif
    g_have_last_swap = 1;
    g_swap_count++;

    if ((g_swap_count % 60ULL) == 0ULL) {
        vibrant_config_reload_if_changed(&g_cfg);
    }
    if (g_swap_count == 120ULL) {
        vibrant_log("INFO", "Shader hook summary: seen=%d dumped=%d patched=%d rollbacks=%d",
                    vibrant_patcher_seen_count(), vibrant_patcher_dumped_count(),
                    vibrant_patcher_patched_count(), vibrant_patcher_rollback_count());
    }
    poll_hotkeys(cpu_ms);

    int w = 0, h = 0;
    if (g_real_GetWindowSizeInPixels && g_real_GetWindowSizeInPixels(window, &w, &h) && w > 0 && h > 0) {
        vibrant_gl_on_swap(w, h, cpu_ms, &g_cfg);
    }

    return g_real_SwapWindow(window);
}
