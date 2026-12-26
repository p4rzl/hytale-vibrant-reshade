#ifndef VIBRANT_CONFIG_H
#define VIBRANT_CONFIG_H

#include <time.h>

typedef struct VibrantConfig {
    /* [general] */
    int enabled;
    char preset[32];
    int dump_shaders;
    int enable_patches;
    int swap_post;
    int use_fp16;

    /* [performance] */
    int adaptive_quality;
    float target_frame_ms;
    int log_frametimes;
    int gpu_timers;

    /* [visuals] */
    float tonemap_strength;
    float exposure;
    float contrast;
    float vibrance;
    float saturation;
    float warm_highlights;
    float cool_shadows;
    int bloom_enabled;
    float bloom_strength;
    float bloom_threshold;
    float sharpness;
    float micro_contrast;
    float shadow_depth;
    float vignette;
    float dither;

    /* [hotkeys] */
    char key_reload[24];
    char key_cycle_preset[24];
    char key_toggle[24];
    char key_log_stats[24];

    /* internal */
    char path[1024];
    time_t last_mtime;
} VibrantConfig;

void vibrant_config_set_defaults(VibrantConfig *cfg);
void vibrant_config_apply_preset(VibrantConfig *cfg, const char *preset_name);
void vibrant_config_cycle_preset(VibrantConfig *cfg);
int vibrant_config_load(VibrantConfig *cfg, const char *ini_path);
int vibrant_config_reload_if_changed(VibrantConfig *cfg);

#endif
