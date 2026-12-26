#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#else
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include "vibrant_log.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
static INIT_ONCE g_log_once = INIT_ONCE_STATIC_INIT;
static CRITICAL_SECTION g_log_cs;

static BOOL CALLBACK init_log_cs(PINIT_ONCE once, PVOID param, PVOID *ctx) {
    (void)once; (void)param; (void)ctx;
    InitializeCriticalSection(&g_log_cs);
    return TRUE;
}

static void log_lock(void) {
    InitOnceExecuteOnce(&g_log_once, init_log_cs, NULL, NULL);
    EnterCriticalSection(&g_log_cs);
}

static void log_unlock(void) {
    LeaveCriticalSection(&g_log_cs);
}
#else
#include <pthread.h>
static pthread_mutex_t g_log_mu = PTHREAD_MUTEX_INITIALIZER;
static void log_lock(void) { pthread_mutex_lock(&g_log_mu); }
static void log_unlock(void) { pthread_mutex_unlock(&g_log_mu); }
#endif

static FILE *g_log_fp = NULL;
static FILE *g_csv_fp = NULL;
static char g_csv_path[1400];

void vibrant_log_init(const char *log_path, const char *csv_path) {
    log_lock();
    if (g_log_fp && g_log_fp != stderr) {
        fclose(g_log_fp);
        g_log_fp = NULL;
    }
    if (log_path && log_path[0]) {
        g_log_fp = fopen(log_path, "a");
    }
    if (!g_log_fp) {
        g_log_fp = stderr;
    }
    if (csv_path && csv_path[0]) {
        snprintf(g_csv_path, sizeof(g_csv_path), "%s", csv_path);
    } else {
        g_csv_path[0] = '\0';
    }
    log_unlock();
}

void vibrant_log_close(void) {
    log_lock();
    if (g_csv_fp) {
        fclose(g_csv_fp);
        g_csv_fp = NULL;
    }
    if (g_log_fp && g_log_fp != stderr) {
        fclose(g_log_fp);
    }
    g_log_fp = NULL;
    log_unlock();
}

void vibrant_log(const char *level, const char *fmt, ...) {
    int hh = 0, mm = 0, ss = 0;
    long ms = 0;
#ifdef _WIN32
    SYSTEMTIME st;
    GetLocalTime(&st);
    hh = (int)st.wHour;
    mm = (int)st.wMinute;
    ss = (int)st.wSecond;
    ms = (long)st.wMilliseconds;
#else
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    struct tm tmv;
    localtime_r(&ts.tv_sec, &tmv);
    hh = tmv.tm_hour;
    mm = tmv.tm_min;
    ss = tmv.tm_sec;
    ms = ts.tv_nsec / 1000000L;
#endif

    log_lock();
    FILE *fp = g_log_fp ? g_log_fp : stderr;
    fprintf(fp, "[%02d:%02d:%02d.%03ld] [Vibrant/%s] ",
            hh, mm, ss, ms, level ? level : "INFO");
    va_list ap;
    va_start(ap, fmt);
    vfprintf(fp, fmt, ap);
    va_end(ap);
    fputc('\n', fp);
    fflush(fp);
    log_unlock();
}

void vibrant_log_frametime(unsigned long long frame_idx,
                           double cpu_ms,
                           double gpu_ms,
                           float quality_scale,
                           int enabled,
                           const char *preset,
                           int csv_enabled) {
    if (!csv_enabled) {
        return;
    }
    log_lock();
    if (!g_csv_fp && g_csv_path[0]) {
        g_csv_fp = fopen(g_csv_path, "w");
        if (g_csv_fp) {
            fputs("frame,cpu_ms,gpu_ms,quality_scale,enabled,preset\n", g_csv_fp);
        }
    }
    if (g_csv_fp) {
        fprintf(g_csv_fp, "%llu,%.3f,%.3f,%.3f,%d,%s\n",
                frame_idx, cpu_ms, gpu_ms, quality_scale, enabled,
                preset ? preset : "unknown");
        if ((frame_idx % 60ULL) == 0ULL) {
            fflush(g_csv_fp);
        }
    }
    log_unlock();
}
