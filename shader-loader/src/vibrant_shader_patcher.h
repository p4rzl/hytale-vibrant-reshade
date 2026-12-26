#ifndef VIBRANT_SHADER_PATCHER_H
#define VIBRANT_SHADER_PATCHER_H

#include <stddef.h>
#include <stdint.h>

void vibrant_patcher_init(const char *dump_dir);
void vibrant_patcher_shutdown(void);
void vibrant_patcher_clear_rules(void);
int vibrant_patcher_load_rules_dir(const char *patches_dir);

/* Process a GLSL shader source before compilation.
 * Returns a malloc'd patched string if modified (caller must free), or NULL if untouched.
 * Stores original source for automatic rollback on compile error.
 */
char *vibrant_patcher_process(unsigned int shader_id,
                              const char *orig_src,
                              int dump_enabled,
                              int patches_enabled);

/* Duplicate stored original GLSL source for compile-error rollback (caller frees, or NULL). */
char *vibrant_patcher_dup_original(unsigned int shader_id, int *out_was_patched);
void vibrant_patcher_mark_rollback(unsigned int shader_id);
void vibrant_patcher_remove_shader(unsigned int shader_id);

int vibrant_patcher_rule_count(void);
int vibrant_patcher_seen_count(void);
int vibrant_patcher_dumped_count(void);
int vibrant_patcher_patched_count(void);
int vibrant_patcher_rollback_count(void);

#endif
