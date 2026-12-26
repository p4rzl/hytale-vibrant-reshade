#ifndef VIBRANT_LOG_H
#define VIBRANT_LOG_H

#include <stddef.h>

void vibrant_log_init(const char *log_path, const char *csv_path);
void vibrant_log_close(void);
void vibrant_log(const char *level, const char *fmt, ...);
void vibrant_log_frametime(unsigned long long frame_idx,
                           double cpu_ms,
                           double gpu_ms,
                           float quality_scale,
                           int enabled,
                           const char *preset,
                           int csv_enabled);

#endif
