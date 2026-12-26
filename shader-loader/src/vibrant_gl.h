#ifndef VIBRANT_GL_H
#define VIBRANT_GL_H

#include "vibrant_config.h"

typedef void *(*VibrantGetProcFn)(const char *name);

void vibrant_gl_set_paths(const char *pack_dir, const char *dump_dir);
void vibrant_gl_init_context(VibrantGetProcFn get_proc, VibrantConfig *cfg);
void vibrant_gl_shutdown(void);

/* Intercept OpenGL entrypoints returned through SDL_GL_GetProcAddress. */
void *vibrant_gl_intercept_proc(const char *name, void *real_fn);

/* Recompile post-process shaders and reload patch rules (safe to call on GL thread). */
int vibrant_gl_reload_shaders(VibrantConfig *cfg);

/* Run Vibrant Visuals finishing pass before SDL_GL_SwapWindow and collect timers. */
void vibrant_gl_on_swap(int width, int height, double cpu_frame_ms, VibrantConfig *cfg);

float vibrant_gl_get_quality_scale(void);
double vibrant_gl_get_last_gpu_ms(void);

#endif
