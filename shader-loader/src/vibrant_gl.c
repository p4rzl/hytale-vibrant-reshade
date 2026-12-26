#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#define VV_GLAPI
#else
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#define VV_GLAPI __stdcall
#endif

#ifdef _MSC_VER
#define VV_THREAD_LOCAL __declspec(thread)
#else
#define VV_THREAD_LOCAL _Thread_local
#endif

#include "vibrant_gl.h"
#include "vibrant_log.h"
#include "vibrant_shader_patcher.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Minimal OpenGL 4.1 Core types & constants (zero direct linkage to libGL.so). */
typedef unsigned int GLenum;
typedef unsigned char GLboolean;
typedef unsigned int GLbitfield;
typedef int GLint;
typedef unsigned int GLuint;
typedef int GLsizei;
typedef float GLfloat;
typedef char GLchar;
typedef uint64_t GLuint64;

#define GL_FALSE 0
#define GL_TRUE 1
#define GL_TRIANGLES 0x0004
#define GL_COLOR_BUFFER_BIT 0x00004000
#define GL_DEPTH_TEST 0x0B71
#define GL_SCISSOR_TEST 0x0C11
#define GL_STENCIL_TEST 0x0B90
#define GL_BLEND 0x0BE2
#define GL_CULL_FACE 0x0B44
#define GL_FRAMEBUFFER_SRGB 0x8DB9
#define GL_DEPTH_WRITEMASK 0x0B72
#define GL_COLOR_WRITEMASK 0x0C23
#define GL_VIEWPORT 0x0BA2
#define GL_CURRENT_PROGRAM 0x8B8D
#define GL_VERTEX_ARRAY_BINDING 0x85B5
#define GL_ACTIVE_TEXTURE 0x84E0
#define GL_TEXTURE_BINDING_2D 0x8069
#define GL_DRAW_FRAMEBUFFER_BINDING 0x8CA6
#define GL_READ_FRAMEBUFFER_BINDING 0x8CAA
#define GL_READ_FRAMEBUFFER 0x8CA8
#define GL_DRAW_FRAMEBUFFER 0x8CA9
#define GL_FRAMEBUFFER 0x8D40
#define GL_COLOR_ATTACHMENT0 0x8CE0
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#define GL_TEXTURE0 0x84C0
#define GL_TEXTURE1 0x84C1
#define GL_TEXTURE_2D 0x0DE1
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803
#define GL_LINEAR 0x2601
#define GL_NEAREST 0x2600
#define GL_CLAMP_TO_EDGE 0x812F
#define GL_RGBA 0x1908
#define GL_RGBA8 0x8058
#define GL_RGBA16F 0x881A
#define GL_UNSIGNED_BYTE 0x1401
#define GL_HALF_FLOAT 0x140B
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_VERTEX_SHADER 0x8B31
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_INFO_LOG_LENGTH 0x8B84
#define GL_VERSION 0x1F02
#define GL_RENDERER 0x1F01
#define GL_VENDOR 0x1F00
#define GL_TIME_ELAPSED 0x88BF
#define GL_QUERY_RESULT 0x8866
#define GL_QUERY_RESULT_AVAILABLE 0x8867
#define GL_DEPTH_COMPONENT16 0x81A5
#define GL_DEPTH_COMPONENT24 0x81A6
#define GL_DEPTH_COMPONENT32 0x81A7
#define GL_DEPTH_COMPONENT32F 0x8CAC
#define GL_DEPTH_COMPONENT 0x1902
#define GL_DEPTH24_STENCIL8 0x88F0
#define GL_DEPTH32F_STENCIL8 0x8CAD

/* GL function pointer table */
typedef GLenum (VV_GLAPI *PFN_glGetError)(void);
typedef const unsigned char *(VV_GLAPI *PFN_glGetString)(GLenum);
typedef void (VV_GLAPI *PFN_glGetIntegerv)(GLenum, GLint *);
typedef void (VV_GLAPI *PFN_glGetBooleanv)(GLenum, GLboolean *);
typedef GLboolean (VV_GLAPI *PFN_glIsEnabled)(GLenum);
typedef void (VV_GLAPI *PFN_glEnable)(GLenum);
typedef void (VV_GLAPI *PFN_glDisable)(GLenum);
typedef void (VV_GLAPI *PFN_glColorMask)(GLboolean, GLboolean, GLboolean, GLboolean);
typedef void (VV_GLAPI *PFN_glDepthMask)(GLboolean);
typedef void (VV_GLAPI *PFN_glViewport)(GLint, GLint, GLsizei, GLsizei);
typedef void (VV_GLAPI *PFN_glActiveTexture)(GLenum);
typedef void (VV_GLAPI *PFN_glGenTextures)(GLsizei, GLuint *);
typedef void (VV_GLAPI *PFN_glDeleteTextures)(GLsizei, const GLuint *);
typedef void (VV_GLAPI *PFN_glBindTexture)(GLenum, GLuint);
typedef void (VV_GLAPI *PFN_glTexStorage2D)(GLenum, GLsizei, GLenum, GLsizei, GLsizei);
typedef void (VV_GLAPI *PFN_glTexImage2D)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *);
typedef void (VV_GLAPI *PFN_glTexParameteri)(GLenum, GLenum, GLint);
typedef void (VV_GLAPI *PFN_glGenFramebuffers)(GLsizei, GLuint *);
typedef void (VV_GLAPI *PFN_glDeleteFramebuffers)(GLsizei, const GLuint *);
typedef void (VV_GLAPI *PFN_glBindFramebuffer)(GLenum, GLuint);
typedef void (VV_GLAPI *PFN_glFramebufferTexture2D)(GLenum, GLenum, GLenum, GLuint, GLint);
typedef GLenum (VV_GLAPI *PFN_glCheckFramebufferStatus)(GLenum);
typedef void (VV_GLAPI *PFN_glBlitFramebuffer)(GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum);
typedef void (VV_GLAPI *PFN_glGenVertexArrays)(GLsizei, GLuint *);
typedef void (VV_GLAPI *PFN_glDeleteVertexArrays)(GLsizei, const GLuint *);
typedef void (VV_GLAPI *PFN_glBindVertexArray)(GLuint);
typedef GLuint (VV_GLAPI *PFN_glCreateShader)(GLenum);
typedef void (VV_GLAPI *PFN_glShaderSource)(GLuint, GLsizei, const GLchar *const *, const GLint *);
typedef void (VV_GLAPI *PFN_glCompileShader)(GLuint);
typedef void (VV_GLAPI *PFN_glGetShaderiv)(GLuint, GLenum, GLint *);
typedef void (VV_GLAPI *PFN_glGetShaderInfoLog)(GLuint, GLsizei, GLsizei *, GLchar *);
typedef void (VV_GLAPI *PFN_glDeleteShader)(GLuint);
typedef GLuint (VV_GLAPI *PFN_glCreateProgram)(void);
typedef void (VV_GLAPI *PFN_glAttachShader)(GLuint, GLuint);
typedef void (VV_GLAPI *PFN_glLinkProgram)(GLuint);
typedef void (VV_GLAPI *PFN_glGetProgramiv)(GLuint, GLenum, GLint *);
typedef void (VV_GLAPI *PFN_glGetProgramInfoLog)(GLuint, GLsizei, GLsizei *, GLchar *);
typedef void (VV_GLAPI *PFN_glUseProgram)(GLuint);
typedef void (VV_GLAPI *PFN_glDeleteProgram)(GLuint);
typedef GLint (VV_GLAPI *PFN_glGetUniformLocation)(GLuint, const GLchar *);
typedef void (VV_GLAPI *PFN_glUniform1i)(GLint, GLint);
typedef void (VV_GLAPI *PFN_glUniform1f)(GLint, GLfloat);
typedef void (VV_GLAPI *PFN_glUniform2f)(GLint, GLfloat, GLfloat);
typedef void (VV_GLAPI *PFN_glDrawArrays)(GLenum, GLint, GLsizei);
typedef void (VV_GLAPI *PFN_glGenQueries)(GLsizei, GLuint *);
typedef void (VV_GLAPI *PFN_glDeleteQueries)(GLsizei, const GLuint *);
typedef void (VV_GLAPI *PFN_glBeginQuery)(GLenum, GLuint);
typedef void (VV_GLAPI *PFN_glEndQuery)(GLenum);
typedef void (VV_GLAPI *PFN_glGetQueryObjectuiv)(GLuint, GLenum, GLuint *);
typedef void (VV_GLAPI *PFN_glGetQueryObjectui64v)(GLuint, GLenum, GLuint64 *);

typedef struct GLProcs {
    PFN_glGetError GetError;
    PFN_glGetString GetString;
    PFN_glGetIntegerv GetIntegerv;
    PFN_glGetBooleanv GetBooleanv;
    PFN_glIsEnabled IsEnabled;
    PFN_glEnable Enable;
    PFN_glDisable Disable;
    PFN_glColorMask ColorMask;
    PFN_glDepthMask DepthMask;
    PFN_glViewport Viewport;
    PFN_glActiveTexture ActiveTexture;
    PFN_glGenTextures GenTextures;
    PFN_glDeleteTextures DeleteTextures;
    PFN_glBindTexture BindTexture;
    PFN_glTexImage2D TexImage2D;
    PFN_glTexParameteri TexParameteri;
    PFN_glGenFramebuffers GenFramebuffers;
    PFN_glDeleteFramebuffers DeleteFramebuffers;
    PFN_glBindFramebuffer BindFramebuffer;
    PFN_glFramebufferTexture2D FramebufferTexture2D;
    PFN_glCheckFramebufferStatus CheckFramebufferStatus;
    PFN_glBlitFramebuffer BlitFramebuffer;
    PFN_glGenVertexArrays GenVertexArrays;
    PFN_glDeleteVertexArrays DeleteVertexArrays;
    PFN_glBindVertexArray BindVertexArray;
    PFN_glCreateShader CreateShader;
    PFN_glShaderSource ShaderSource;
    PFN_glCompileShader CompileShader;
    PFN_glGetShaderiv GetShaderiv;
    PFN_glGetShaderInfoLog GetShaderInfoLog;
    PFN_glDeleteShader DeleteShader;
    PFN_glCreateProgram CreateProgram;
    PFN_glAttachShader AttachShader;
    PFN_glLinkProgram LinkProgram;
    PFN_glGetProgramiv GetProgramiv;
    PFN_glGetProgramInfoLog GetProgramInfoLog;
    PFN_glUseProgram UseProgram;
    PFN_glDeleteProgram DeleteProgram;
    PFN_glGetUniformLocation GetUniformLocation;
    PFN_glUniform1i Uniform1i;
    PFN_glUniform1f Uniform1f;
    PFN_glUniform2f Uniform2f;
    PFN_glDrawArrays DrawArrays;
    PFN_glGenQueries GenQueries;
    PFN_glDeleteQueries DeleteQueries;
    PFN_glBeginQuery BeginQuery;
    PFN_glEndQuery EndQuery;
    PFN_glGetQueryObjectuiv GetQueryObjectuiv;
    PFN_glGetQueryObjectui64v GetQueryObjectui64v;
} GLProcs;

typedef struct Uniforms {
    GLint scene_tex;
    GLint bloom_tex;
    GLint inv_res;
    GLint bloom_inv_res;
    GLint enabled;
    GLint bloom_enabled;
    GLint bloom_strength;
    GLint tonemap_strength;
    GLint exposure;
    GLint contrast;
    GLint vibrance;
    GLint saturation;
    GLint warm_highlights;
    GLint cool_shadows;
    GLint sharpness;
    GLint micro_contrast;
    GLint shadow_depth;
    GLint vignette;
    GLint dither;
    GLint quality_scale;

    GLint b_scene_tex;
    GLint b_inv_res;
    GLint b_threshold;
} Uniforms;

typedef struct VibrantGLState {
    int ready;
    int resources_ok;
    GLProcs gl;
    VibrantConfig *cfg_ref;

    char pack_dir[1024];
    char dump_dir[1024];

    GLuint vao;
    GLuint post_prog;
    GLuint bloom_prog;
    Uniforms u;

    int rt_w;
    int rt_h;
    int rt_fp16;
    GLuint scene_tex;
    GLuint scene_fbo;
    GLuint bloom_tex;
    GLuint bloom_fbo;

    /* Double-buffered GL_TIME_ELAPSED queries (zero stall) */
    GLuint queries[3];
    int query_issued[3];
    int query_cursor;
    double last_gpu_ms;
    double ema_frame_ms;
    float quality_scale;
    unsigned long long frame_idx;
} VibrantGLState;

static VibrantGLState g_state;
static VV_THREAD_LOCAL int g_in_internal = 0;

/* Real hooked game GL functions */
static PFN_glShaderSource g_real_ShaderSource = NULL;
static PFN_glCompileShader g_real_CompileShader = NULL;
static PFN_glDeleteShader g_real_DeleteShader = NULL;
static PFN_glTexImage2D g_real_TexImage2D = NULL;
static PFN_glTexStorage2D g_real_TexStorage2D = NULL;
static int g_depth_logs = 0;

static int is_depth_format(GLenum fmt) {
    return fmt == GL_DEPTH_COMPONENT || fmt == GL_DEPTH_COMPONENT16 ||
           fmt == GL_DEPTH_COMPONENT24 || fmt == GL_DEPTH_COMPONENT32 ||
           fmt == GL_DEPTH_COMPONENT32F || fmt == GL_DEPTH24_STENCIL8 ||
           fmt == GL_DEPTH32F_STENCIL8;
}

static void VV_GLAPI API_hook_glTexImage2D(GLenum target, GLint level, GLint internalformat,
                                  GLsizei width, GLsizei height, GLint border,
                                  GLenum format, GLenum type, const void *data) {
    if (!g_in_internal && g_state.cfg_ref && g_state.cfg_ref->dump_shaders &&
        level == 0 && width >= 512 && height >= 512 && is_depth_format((GLenum)internalformat) &&
        g_depth_logs < 32) {
        g_depth_logs++;
        vibrant_log("INFO", "DepthTex(TexImage2D) target=0x%x size=%dx%d internalfmt=0x%x type=0x%x",
                    target, width, height, (unsigned)internalformat, type);
    }
    if (g_real_TexImage2D) {
        g_real_TexImage2D(target, level, internalformat, width, height, border, format, type, data);
    }
}

static void VV_GLAPI API_hook_glTexStorage2D(GLenum target, GLsizei levels, GLenum internalformat,
                                    GLsizei width, GLsizei height) {
    if (!g_in_internal && g_state.cfg_ref && g_state.cfg_ref->dump_shaders &&
        width >= 512 && height >= 512 && is_depth_format(internalformat) &&
        g_depth_logs < 32) {
        g_depth_logs++;
        vibrant_log("INFO", "DepthTex(TexStorage2D) target=0x%x size=%dx%d levels=%d internalfmt=0x%x",
                    target, width, height, levels, (unsigned)internalformat);
    }
    if (g_real_TexStorage2D) {
        g_real_TexStorage2D(target, levels, internalformat, width, height);
    }
}

static char *read_file_text(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return NULL;
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    if (sz <= 0 || sz > 2 * 1024 * 1024) {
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

static char *concat_shader_sources(GLsizei count, const GLchar *const *strings, const GLint *lengths) {
    if (count <= 0 || !strings) return NULL;
    size_t total = 0;
    for (GLsizei i = 0; i < count; i++) {
        if (!strings[i]) continue;
        if (lengths && lengths[i] >= 0) total += (size_t)lengths[i];
        else total += strlen(strings[i]);
    }
    char *out = malloc(total + 1);
    if (!out) return NULL;
    size_t pos = 0;
    for (GLsizei i = 0; i < count; i++) {
        if (!strings[i]) continue;
        size_t n = (lengths && lengths[i] >= 0) ? (size_t)lengths[i] : strlen(strings[i]);
        memcpy(out + pos, strings[i], n);
        pos += n;
    }
    out[pos] = '\0';
    return out;
}

static void VV_GLAPI API_hook_glShaderSource(GLuint shader, GLsizei count,
                                    const GLchar *const *string, const GLint *length) {
    if (!g_real_ShaderSource) return;
    if (g_in_internal || !g_state.cfg_ref) {
        g_real_ShaderSource(shader, count, string, length);
        return;
    }

    char *orig = concat_shader_sources(count, string, length);
    if (!orig) {
        g_real_ShaderSource(shader, count, string, length);
        return;
    }

    char *patched = vibrant_patcher_process(shader, orig,
                                            g_state.cfg_ref->dump_shaders,
                                            g_state.cfg_ref->enable_patches);
    if (patched) {
        const GLchar *ptr = patched;
        GLint plen = (GLint)strlen(patched);
        g_real_ShaderSource(shader, 1, &ptr, &plen);
        free(patched);
    } else {
        g_real_ShaderSource(shader, count, string, length);
    }
    free(orig);
}

static void VV_GLAPI API_hook_glCompileShader(GLuint shader) {
    if (!g_real_CompileShader) return;
    g_real_CompileShader(shader);

    if (g_in_internal || !g_state.gl.GetShaderiv) return;
    GLint ok = GL_TRUE;
    g_state.gl.GetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok == GL_TRUE) return;

    int was_patched = 0;
    char *orig = vibrant_patcher_dup_original(shader, &was_patched);
    if (was_patched && orig && g_real_ShaderSource) {
        char logbuf[2048];
        GLsizei loglen = 0;
        if (g_state.gl.GetShaderInfoLog) {
            g_state.gl.GetShaderInfoLog(shader, (GLsizei)sizeof(logbuf) - 1, &loglen, logbuf);
            logbuf[loglen] = '\0';
        } else {
            logbuf[0] = '\0';
        }
        vibrant_log("WARN", "Patched shader %u failed to compile; rolling back to original GLSL. Log: %s",
                    shader, logbuf);
        vibrant_patcher_mark_rollback(shader);
        const GLchar *ptr = orig;
        GLint olen = (GLint)strlen(orig);
        g_real_ShaderSource(shader, 1, &ptr, &olen);
        g_real_CompileShader(shader);
    }
    free(orig);
}

static void VV_GLAPI API_hook_glDeleteShader(GLuint shader) {
    if (!g_in_internal) {
        vibrant_patcher_remove_shader(shader);
    }
    if (g_real_DeleteShader) {
        g_real_DeleteShader(shader);
    }
}

void *vibrant_gl_intercept_proc(const char *name, void *real_fn) {
    if (!name || !real_fn) return real_fn;
    if (strcmp(name, "glShaderSource") == 0) {
        g_real_ShaderSource = (PFN_glShaderSource)real_fn;
        return (void *)&API_hook_glShaderSource;
    }
    if (strcmp(name, "glCompileShader") == 0) {
        g_real_CompileShader = (PFN_glCompileShader)real_fn;
        return (void *)&API_hook_glCompileShader;
    }
    if (strcmp(name, "glDeleteShader") == 0) {
        g_real_DeleteShader = (PFN_glDeleteShader)real_fn;
        return (void *)&API_hook_glDeleteShader;
    }
    if (strcmp(name, "glTexImage2D") == 0) {
        g_real_TexImage2D = (PFN_glTexImage2D)real_fn;
        return (void *)&API_hook_glTexImage2D;
    }
    if (strcmp(name, "glTexStorage2D") == 0) {
        g_real_TexStorage2D = (PFN_glTexStorage2D)real_fn;
        return (void *)&API_hook_glTexStorage2D;
    }
    return real_fn;
}

static int load_gl_procs(VibrantGetProcFn get_proc, GLProcs *p) {
    memset(p, 0, sizeof(*p));
#define LOAD(field, name) p->field = (PFN_##name)get_proc(#name)
    LOAD(GetError, glGetError);
    LOAD(GetString, glGetString);
    LOAD(GetIntegerv, glGetIntegerv);
    LOAD(GetBooleanv, glGetBooleanv);
    LOAD(IsEnabled, glIsEnabled);
    LOAD(Enable, glEnable);
    LOAD(Disable, glDisable);
    LOAD(ColorMask, glColorMask);
    LOAD(DepthMask, glDepthMask);
    LOAD(Viewport, glViewport);
    LOAD(ActiveTexture, glActiveTexture);
    LOAD(GenTextures, glGenTextures);
    LOAD(DeleteTextures, glDeleteTextures);
    LOAD(BindTexture, glBindTexture);
    LOAD(TexImage2D, glTexImage2D);
    LOAD(TexParameteri, glTexParameteri);
    LOAD(GenFramebuffers, glGenFramebuffers);
    LOAD(DeleteFramebuffers, glDeleteFramebuffers);
    LOAD(BindFramebuffer, glBindFramebuffer);
    LOAD(FramebufferTexture2D, glFramebufferTexture2D);
    LOAD(CheckFramebufferStatus, glCheckFramebufferStatus);
    LOAD(BlitFramebuffer, glBlitFramebuffer);
    LOAD(GenVertexArrays, glGenVertexArrays);
    LOAD(DeleteVertexArrays, glDeleteVertexArrays);
    LOAD(BindVertexArray, glBindVertexArray);
    LOAD(CreateShader, glCreateShader);
    LOAD(ShaderSource, glShaderSource);
    LOAD(CompileShader, glCompileShader);
    LOAD(GetShaderiv, glGetShaderiv);
    LOAD(GetShaderInfoLog, glGetShaderInfoLog);
    LOAD(DeleteShader, glDeleteShader);
    LOAD(CreateProgram, glCreateProgram);
    LOAD(AttachShader, glAttachShader);
    LOAD(LinkProgram, glLinkProgram);
    LOAD(GetProgramiv, glGetProgramiv);
    LOAD(GetProgramInfoLog, glGetProgramInfoLog);
    LOAD(UseProgram, glUseProgram);
    LOAD(DeleteProgram, glDeleteProgram);
    LOAD(GetUniformLocation, glGetUniformLocation);
    LOAD(Uniform1i, glUniform1i);
    LOAD(Uniform1f, glUniform1f);
    LOAD(Uniform2f, glUniform2f);
    LOAD(DrawArrays, glDrawArrays);
    LOAD(GenQueries, glGenQueries);
    LOAD(DeleteQueries, glDeleteQueries);
    LOAD(BeginQuery, glBeginQuery);
    LOAD(EndQuery, glEndQuery);
    LOAD(GetQueryObjectuiv, glGetQueryObjectuiv);
    LOAD(GetQueryObjectui64v, glGetQueryObjectui64v);
#undef LOAD

    /* Preserve real shader functions even if caller loaded them before hooking. */
    if (!g_real_ShaderSource) g_real_ShaderSource = p->ShaderSource;
    if (!g_real_CompileShader) g_real_CompileShader = p->CompileShader;
    if (!g_real_DeleteShader) g_real_DeleteShader = p->DeleteShader;

    return p->CreateShader && p->ShaderSource && p->CompileShader && p->CreateProgram &&
           p->LinkProgram && p->UseProgram && p->GenTextures && p->GenFramebuffers &&
           p->BlitFramebuffer && p->GenVertexArrays && p->DrawArrays && p->GetIntegerv &&
           p->Viewport && p->ActiveTexture && p->BindFramebuffer && p->BindTexture &&
           p->BindVertexArray;
}

static GLuint compile_stage(GLenum stage, const char *path) {
    GLProcs *gl = &g_state.gl;
    char *src = read_file_text(path);
    if (!src) {
        vibrant_log("ERROR", "Failed to read shader file: %s", path);
        return 0;
    }
    GLuint sh = gl->CreateShader(stage);
    const GLchar *ptr = src;
    GLint len = (GLint)strlen(src);
    gl->ShaderSource(sh, 1, &ptr, &len);
    gl->CompileShader(sh);
    free(src);

    GLint ok = GL_FALSE;
    gl->GetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char logbuf[2048];
        GLsizei loglen = 0;
        gl->GetShaderInfoLog(sh, (GLsizei)sizeof(logbuf) - 1, &loglen, logbuf);
        logbuf[loglen] = '\0';
        vibrant_log("ERROR", "Shader compile failed (%s): %s", path, logbuf);
        gl->DeleteShader(sh);
        return 0;
    }
    return sh;
}

static GLuint link_program(const char *vert_path, const char *frag_path) {
    GLProcs *gl = &g_state.gl;
    GLuint vs = compile_stage(GL_VERTEX_SHADER, vert_path);
    if (!vs) return 0;
    GLuint fs = compile_stage(GL_FRAGMENT_SHADER, frag_path);
    if (!fs) {
        gl->DeleteShader(vs);
        return 0;
    }
    GLuint prog = gl->CreateProgram();
    gl->AttachShader(prog, vs);
    gl->AttachShader(prog, fs);
    gl->LinkProgram(prog);
    gl->DeleteShader(vs);
    gl->DeleteShader(fs);

    GLint ok = GL_FALSE;
    gl->GetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char logbuf[2048];
        GLsizei loglen = 0;
        gl->GetProgramInfoLog(prog, (GLsizei)sizeof(logbuf) - 1, &loglen, logbuf);
        logbuf[loglen] = '\0';
        vibrant_log("ERROR", "Program link failed (%s + %s): %s", vert_path, frag_path, logbuf);
        gl->DeleteProgram(prog);
        return 0;
    }
    return prog;
}

static void destroy_render_targets(void) {
    GLProcs *gl = &g_state.gl;
    if (!g_state.ready) return;
    if (g_state.scene_fbo) { gl->DeleteFramebuffers(1, &g_state.scene_fbo); g_state.scene_fbo = 0; }
    if (g_state.scene_tex) { gl->DeleteTextures(1, &g_state.scene_tex); g_state.scene_tex = 0; }
    if (g_state.bloom_fbo) { gl->DeleteFramebuffers(1, &g_state.bloom_fbo); g_state.bloom_fbo = 0; }
    if (g_state.bloom_tex) { gl->DeleteTextures(1, &g_state.bloom_tex); g_state.bloom_tex = 0; }
    g_state.rt_w = 0;
    g_state.rt_h = 0;
}

static int ensure_render_targets(int w, int h, int want_fp16) {
    GLProcs *gl = &g_state.gl;
    if (w < 4 || h < 4) return 0;
    if (g_state.rt_w == w && g_state.rt_h == h && g_state.rt_fp16 == want_fp16 &&
        g_state.scene_fbo && g_state.bloom_fbo) {
        return 1;
    }

    destroy_render_targets();

    GLint internal_fmt = want_fp16 ? GL_RGBA16F : GL_RGBA8;
    GLenum pix_type = want_fp16 ? GL_HALF_FLOAT : GL_UNSIGNED_BYTE;

    /* Full-res scene capture target */
    gl->GenTextures(1, &g_state.scene_tex);
    gl->BindTexture(GL_TEXTURE_2D, g_state.scene_tex);
    gl->TexImage2D(GL_TEXTURE_2D, 0, internal_fmt, w, h, 0, GL_RGBA, pix_type, NULL);
    gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    gl->GenFramebuffers(1, &g_state.scene_fbo);
    gl->BindFramebuffer(GL_FRAMEBUFFER, g_state.scene_fbo);
    gl->FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g_state.scene_tex, 0);

    GLenum status = gl->CheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE && want_fp16) {
        /* Safe fallback to RGBA8 if driver rejects FP16 color attachment. */
        vibrant_log("WARN", "RGBA16F FBO incomplete (0x%x); falling back to RGBA8", status);
        internal_fmt = GL_RGBA8;
        pix_type = GL_UNSIGNED_BYTE;
        want_fp16 = 0;
        gl->BindTexture(GL_TEXTURE_2D, g_state.scene_tex);
        gl->TexImage2D(GL_TEXTURE_2D, 0, internal_fmt, w, h, 0, GL_RGBA, pix_type, NULL);
        status = gl->CheckFramebufferStatus(GL_FRAMEBUFFER);
    }
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        vibrant_log("ERROR", "Scene FBO incomplete (0x%x)", status);
        destroy_render_targets();
        return 0;
    }

    /* Half-res bloom extraction target */
    int bw = (w / 2) > 2 ? (w / 2) : 2;
    int bh = (h / 2) > 2 ? (h / 2) : 2;
    gl->GenTextures(1, &g_state.bloom_tex);
    gl->BindTexture(GL_TEXTURE_2D, g_state.bloom_tex);
    gl->TexImage2D(GL_TEXTURE_2D, 0, internal_fmt, bw, bh, 0, GL_RGBA, pix_type, NULL);
    gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    gl->GenFramebuffers(1, &g_state.bloom_fbo);
    gl->BindFramebuffer(GL_FRAMEBUFFER, g_state.bloom_fbo);
    gl->FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g_state.bloom_tex, 0);
    if (gl->CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        vibrant_log("ERROR", "Bloom FBO incomplete");
        destroy_render_targets();
        return 0;
    }

    g_state.rt_w = w;
    g_state.rt_h = h;
    g_state.rt_fp16 = want_fp16;
    vibrant_log("INFO", "Allocated render targets %dx%d (%s) + bloom %dx%d",
                w, h, want_fp16 ? "RGBA16F" : "RGBA8", bw, bh);
    return 1;
}

void vibrant_gl_set_paths(const char *pack_dir, const char *dump_dir) {
    if (pack_dir && pack_dir[0]) snprintf(g_state.pack_dir, sizeof(g_state.pack_dir), "%s", pack_dir);
    if (dump_dir && dump_dir[0]) snprintf(g_state.dump_dir, sizeof(g_state.dump_dir), "%s", dump_dir);
}

int vibrant_gl_reload_shaders(VibrantConfig *cfg) {
    if (!g_state.ready) return 0;
    g_state.cfg_ref = cfg;

    char vert_path[1200], post_path[1200], bloom_path[1200], patches_dir[1200];
    snprintf(vert_path, sizeof(vert_path), "%s/shaders/vibrant_post.vert", g_state.pack_dir);
    snprintf(post_path, sizeof(post_path), "%s/shaders/vibrant_post.frag", g_state.pack_dir);
    snprintf(bloom_path, sizeof(bloom_path), "%s/shaders/vibrant_bloom_bright.frag", g_state.pack_dir);
    snprintf(patches_dir, sizeof(patches_dir), "%s/patches", g_state.pack_dir);

    vibrant_patcher_init(g_state.dump_dir);
    vibrant_patcher_load_rules_dir(patches_dir);

    g_in_internal = 1;
    GLuint new_post = link_program(vert_path, post_path);
    GLuint new_bloom = link_program(vert_path, bloom_path);
    g_in_internal = 0;

    if (!new_post || !new_bloom) {
        if (new_post) g_state.gl.DeleteProgram(new_post);
        if (new_bloom) g_state.gl.DeleteProgram(new_bloom);
        vibrant_log("WARN", "Shader reload failed; keeping previous active shaders.");
        return 0;
    }

    if (g_state.post_prog) g_state.gl.DeleteProgram(g_state.post_prog);
    if (g_state.bloom_prog) g_state.gl.DeleteProgram(g_state.bloom_prog);
    g_state.post_prog = new_post;
    g_state.bloom_prog = new_bloom;

    GLProcs *gl = &g_state.gl;
    Uniforms *u = &g_state.u;
    u->scene_tex = gl->GetUniformLocation(new_post, "uSceneTex");
    u->bloom_tex = gl->GetUniformLocation(new_post, "uBloomTex");
    u->inv_res = gl->GetUniformLocation(new_post, "uInvResolution");
    u->bloom_inv_res = gl->GetUniformLocation(new_post, "uBloomInvResolution");
    u->enabled = gl->GetUniformLocation(new_post, "uEnabled");
    u->bloom_enabled = gl->GetUniformLocation(new_post, "uBloomEnabled");
    u->bloom_strength = gl->GetUniformLocation(new_post, "uBloomStrength");
    u->tonemap_strength = gl->GetUniformLocation(new_post, "uTonemapStrength");
    u->exposure = gl->GetUniformLocation(new_post, "uExposure");
    u->contrast = gl->GetUniformLocation(new_post, "uContrast");
    u->vibrance = gl->GetUniformLocation(new_post, "uVibrance");
    u->saturation = gl->GetUniformLocation(new_post, "uSaturation");
    u->warm_highlights = gl->GetUniformLocation(new_post, "uWarmHighlights");
    u->cool_shadows = gl->GetUniformLocation(new_post, "uCoolShadows");
    u->sharpness = gl->GetUniformLocation(new_post, "uSharpness");
    u->micro_contrast = gl->GetUniformLocation(new_post, "uMicroContrast");
    u->shadow_depth = gl->GetUniformLocation(new_post, "uShadowDepth");
    u->vignette = gl->GetUniformLocation(new_post, "uVignette");
    u->dither = gl->GetUniformLocation(new_post, "uDither");
    u->quality_scale = gl->GetUniformLocation(new_post, "uQualityScale");

    u->b_scene_tex = gl->GetUniformLocation(new_bloom, "uSceneTex");
    u->b_inv_res = gl->GetUniformLocation(new_bloom, "uInvResolution");
    u->b_threshold = gl->GetUniformLocation(new_bloom, "uBloomThreshold");

    g_state.resources_ok = 1;
    vibrant_log("INFO", "Loaded Vibrant Visuals GLSL programs cleanly from %s", g_state.pack_dir);
    return 1;
}

void vibrant_gl_init_context(VibrantGetProcFn get_proc, VibrantConfig *cfg) {
    if (g_state.ready) {
        g_state.cfg_ref = cfg;
        return;
    }
    if (!get_proc) return;
    if (!load_gl_procs(get_proc, &g_state.gl)) {
        vibrant_log("ERROR", "Missing required OpenGL 4.1 entrypoints; Vibrant Visuals disabled.");
        return;
    }
    g_state.ready = 1;
    g_state.cfg_ref = cfg;
    g_state.quality_scale = 1.0f;
    g_state.ema_frame_ms = cfg ? cfg->target_frame_ms : 16.6;

    const char *ver = g_state.gl.GetString ? (const char *)g_state.gl.GetString(GL_VERSION) : "unknown";
    const char *ren = g_state.gl.GetString ? (const char *)g_state.gl.GetString(GL_RENDERER) : "unknown";
    const char *ven = g_state.gl.GetString ? (const char *)g_state.gl.GetString(GL_VENDOR) : "unknown";
    vibrant_log("INFO", "GL context active: %s | %s | %s", ven, ren, ver);

    g_in_internal = 1;
    g_state.gl.GenVertexArrays(1, &g_state.vao);
    if (g_state.gl.GenQueries) {
        g_state.gl.GenQueries(3, g_state.queries);
    }
    g_in_internal = 0;

    vibrant_gl_reload_shaders(cfg);
}

void vibrant_gl_shutdown(void) {
    if (!g_state.ready) return;
    g_in_internal = 1;
    destroy_render_targets();
    if (g_state.post_prog) { g_state.gl.DeleteProgram(g_state.post_prog); g_state.post_prog = 0; }
    if (g_state.bloom_prog) { g_state.gl.DeleteProgram(g_state.bloom_prog); g_state.bloom_prog = 0; }
    if (g_state.vao) { g_state.gl.DeleteVertexArrays(1, &g_state.vao); g_state.vao = 0; }
    if (g_state.gl.DeleteQueries && g_state.queries[0]) {
        g_state.gl.DeleteQueries(3, g_state.queries);
        memset(g_state.queries, 0, sizeof(g_state.queries));
    }
    g_in_internal = 0;
    vibrant_patcher_shutdown();
    g_state.ready = 0;
    g_state.resources_ok = 0;
}

typedef struct SavedGLState {
    GLint prog, vao, draw_fbo, read_fbo, active_tex, tex0, tex1;
    GLint viewport[4];
    GLboolean scissor, depth, stencil, blend, cull, srgb;
    GLboolean depth_mask, color_mask[4];
} SavedGLState;

static void save_gl_state(GLProcs *gl, SavedGLState *s) {
    gl->GetIntegerv(GL_CURRENT_PROGRAM, &s->prog);
    gl->GetIntegerv(GL_VERTEX_ARRAY_BINDING, &s->vao);
    gl->GetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &s->draw_fbo);
    gl->GetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &s->read_fbo);
    gl->GetIntegerv(GL_ACTIVE_TEXTURE, &s->active_tex);
    gl->GetIntegerv(GL_VIEWPORT, s->viewport);

    gl->ActiveTexture(GL_TEXTURE0);
    gl->GetIntegerv(GL_TEXTURE_BINDING_2D, &s->tex0);
    gl->ActiveTexture(GL_TEXTURE1);
    gl->GetIntegerv(GL_TEXTURE_BINDING_2D, &s->tex1);

    s->scissor = gl->IsEnabled(GL_SCISSOR_TEST);
    s->depth = gl->IsEnabled(GL_DEPTH_TEST);
    s->stencil = gl->IsEnabled(GL_STENCIL_TEST);
    s->blend = gl->IsEnabled(GL_BLEND);
    s->cull = gl->IsEnabled(GL_CULL_FACE);
    s->srgb = gl->IsEnabled(GL_FRAMEBUFFER_SRGB);
    gl->GetBooleanv(GL_DEPTH_WRITEMASK, &s->depth_mask);
    gl->GetBooleanv(GL_COLOR_WRITEMASK, s->color_mask);
}

static void restore_gl_state(GLProcs *gl, const SavedGLState *s) {
    gl->ActiveTexture(GL_TEXTURE1);
    gl->BindTexture(GL_TEXTURE_2D, (GLuint)s->tex1);
    gl->ActiveTexture(GL_TEXTURE0);
    gl->BindTexture(GL_TEXTURE_2D, (GLuint)s->tex0);
    gl->ActiveTexture((GLenum)s->active_tex);

    gl->BindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)s->read_fbo);
    gl->BindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)s->draw_fbo);
    gl->BindVertexArray((GLuint)s->vao);
    gl->UseProgram((GLuint)s->prog);
    gl->Viewport(s->viewport[0], s->viewport[1], s->viewport[2], s->viewport[3]);

    if (s->scissor) gl->Enable(GL_SCISSOR_TEST); else gl->Disable(GL_SCISSOR_TEST);
    if (s->depth) gl->Enable(GL_DEPTH_TEST); else gl->Disable(GL_DEPTH_TEST);
    if (s->stencil) gl->Enable(GL_STENCIL_TEST); else gl->Disable(GL_STENCIL_TEST);
    if (s->blend) gl->Enable(GL_BLEND); else gl->Disable(GL_BLEND);
    if (s->cull) gl->Enable(GL_CULL_FACE); else gl->Disable(GL_CULL_FACE);
    if (s->srgb) gl->Enable(GL_FRAMEBUFFER_SRGB); else gl->Disable(GL_FRAMEBUFFER_SRGB);
    gl->DepthMask(s->depth_mask);
    gl->ColorMask(s->color_mask[0], s->color_mask[1], s->color_mask[2], s->color_mask[3]);
}

static void update_adaptive_quality(const VibrantConfig *cfg, double cpu_frame_ms) {
    double metric = (cfg->gpu_timers && g_state.last_gpu_ms > 0.01)
                        ? g_state.last_gpu_ms
                        : cpu_frame_ms;
    if (metric > 0.01 && metric < 200.0) {
        g_state.ema_frame_ms = g_state.ema_frame_ms * 0.90 + metric * 0.10;
    }

    if (!cfg->adaptive_quality) {
        g_state.quality_scale = 1.0f;
        return;
    }

    /* When using GPU timer queries, throttle against a budget slice (~20% of frame for post-process).
     * When using CPU frame time, throttle against target_frame_ms. */
    double budget = (cfg->gpu_timers && g_state.last_gpu_ms > 0.01)
                        ? (double)cfg->target_frame_ms * 0.25
                        : (double)cfg->target_frame_ms;

    if (g_state.ema_frame_ms > budget * 1.10) {
        g_state.quality_scale -= 0.05f;
        if (g_state.quality_scale < 0.20f) g_state.quality_scale = 0.20f;
    } else if (g_state.ema_frame_ms < budget * 0.80) {
        g_state.quality_scale += 0.02f;
        if (g_state.quality_scale > 1.0f) g_state.quality_scale = 1.0f;
    }
}

void vibrant_gl_on_swap(int width, int height, double cpu_frame_ms, VibrantConfig *cfg) {
    if (!g_state.ready || !g_state.resources_ok || !cfg) return;
    g_state.cfg_ref = cfg;
    g_state.frame_idx++;

    GLProcs *gl = &g_state.gl;
    int can_timer = cfg->gpu_timers && gl->BeginQuery && gl->EndQuery &&
                    gl->GetQueryObjectuiv && gl->GetQueryObjectui64v && g_state.queries[0];

    /* Read previous timer result without stalling */
    if (can_timer) {
        int read_slot = (g_state.query_cursor + 1) % 3;
        if (g_state.query_issued[read_slot]) {
            GLuint avail = 0;
            gl->GetQueryObjectuiv(g_state.queries[read_slot], GL_QUERY_RESULT_AVAILABLE, &avail);
            if (avail) {
                GLuint64 ns = 0;
                gl->GetQueryObjectui64v(g_state.queries[read_slot], GL_QUERY_RESULT, &ns);
                g_state.last_gpu_ms = (double)ns / 1e6;
                g_state.query_issued[read_slot] = 0;
            }
        }
    }

    update_adaptive_quality(cfg, cpu_frame_ms);

    if (!cfg->enabled || !cfg->swap_post) {
        vibrant_log_frametime(g_state.frame_idx, cpu_frame_ms, g_state.last_gpu_ms,
                              g_state.quality_scale, cfg->enabled, cfg->preset, cfg->log_frametimes);
        return;
    }

    g_in_internal = 1;
    SavedGLState saved;
    save_gl_state(gl, &saved);

    if (ensure_render_targets(width, height, cfg->use_fp16)) {
        int cur_slot = g_state.query_cursor;
        if (can_timer && !g_state.query_issued[cur_slot]) {
            gl->BeginQuery(GL_TIME_ELAPSED, g_state.queries[cur_slot]);
        }

        gl->Disable(GL_SCISSOR_TEST);
        gl->Disable(GL_DEPTH_TEST);
        gl->Disable(GL_STENCIL_TEST);
        gl->Disable(GL_BLEND);
        gl->Disable(GL_CULL_FACE);
        gl->Disable(GL_FRAMEBUFFER_SRGB);
        gl->DepthMask(GL_FALSE);
        gl->ColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

        /* 1. Capture active default framebuffer cleanly (resolves MSAA if present). */
        gl->BindFramebuffer(GL_READ_FRAMEBUFFER, 0);
        gl->BindFramebuffer(GL_DRAW_FRAMEBUFFER, g_state.scene_fbo);
        gl->BlitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT, GL_NEAREST);

        gl->BindVertexArray(g_state.vao);

        int bw = (width / 2) > 2 ? (width / 2) : 2;
        int bh = (height / 2) > 2 ? (height / 2) : 2;
        int run_bloom = cfg->bloom_enabled && cfg->bloom_strength > 0.001f &&
                        g_state.quality_scale > 0.20f;

        /* 2. Optional half-resolution Karis bloom bright-pass */
        if (run_bloom) {
            gl->BindFramebuffer(GL_DRAW_FRAMEBUFFER, g_state.bloom_fbo);
            gl->Viewport(0, 0, bw, bh);
            gl->UseProgram(g_state.bloom_prog);
            gl->ActiveTexture(GL_TEXTURE0);
            gl->BindTexture(GL_TEXTURE_2D, g_state.scene_tex);
            gl->Uniform1i(g_state.u.b_scene_tex, 0);
            gl->Uniform2f(g_state.u.b_inv_res, 1.0f / (float)width, 1.0f / (float)height);
            gl->Uniform1f(g_state.u.b_threshold, cfg->bloom_threshold);
            gl->DrawArrays(GL_TRIANGLES, 0, 3);
        }

        /* 3. Main Vibrant Visuals finishing pass -> default framebuffer */
        gl->BindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
        gl->Viewport(0, 0, width, height);
        gl->UseProgram(g_state.post_prog);
        gl->ActiveTexture(GL_TEXTURE0);
        gl->BindTexture(GL_TEXTURE_2D, g_state.scene_tex);
        gl->ActiveTexture(GL_TEXTURE1);
        gl->BindTexture(GL_TEXTURE_2D, g_state.bloom_tex);

        gl->Uniform1i(g_state.u.scene_tex, 0);
        gl->Uniform1i(g_state.u.bloom_tex, 1);
        gl->Uniform2f(g_state.u.inv_res, 1.0f / (float)width, 1.0f / (float)height);
        gl->Uniform2f(g_state.u.bloom_inv_res, 1.0f / (float)bw, 1.0f / (float)bh);
        gl->Uniform1i(g_state.u.enabled, cfg->enabled ? 1 : 0);
        gl->Uniform1i(g_state.u.bloom_enabled, run_bloom ? 1 : 0);
        gl->Uniform1f(g_state.u.bloom_strength, cfg->bloom_strength);
        gl->Uniform1f(g_state.u.tonemap_strength, cfg->tonemap_strength);
        gl->Uniform1f(g_state.u.exposure, cfg->exposure);
        gl->Uniform1f(g_state.u.contrast, cfg->contrast);
        gl->Uniform1f(g_state.u.vibrance, cfg->vibrance);
        gl->Uniform1f(g_state.u.saturation, cfg->saturation);
        gl->Uniform1f(g_state.u.warm_highlights, cfg->warm_highlights);
        gl->Uniform1f(g_state.u.cool_shadows, cfg->cool_shadows);
        gl->Uniform1f(g_state.u.sharpness, cfg->sharpness);
        gl->Uniform1f(g_state.u.micro_contrast, cfg->micro_contrast);
        gl->Uniform1f(g_state.u.shadow_depth, cfg->shadow_depth);
        gl->Uniform1f(g_state.u.vignette, cfg->vignette);
        gl->Uniform1f(g_state.u.dither, cfg->dither);
        gl->Uniform1f(g_state.u.quality_scale, g_state.quality_scale);

        gl->DrawArrays(GL_TRIANGLES, 0, 3);

        if (can_timer && !g_state.query_issued[cur_slot]) {
            gl->EndQuery(GL_TIME_ELAPSED);
            g_state.query_issued[cur_slot] = 1;
            g_state.query_cursor = (cur_slot + 1) % 3;
        }
    }

    restore_gl_state(gl, &saved);
    g_in_internal = 0;

    vibrant_log_frametime(g_state.frame_idx, cpu_frame_ms, g_state.last_gpu_ms,
                          g_state.quality_scale, 1, cfg->preset, cfg->log_frametimes);
}

float vibrant_gl_get_quality_scale(void) {
    return g_state.quality_scale;
}

double vibrant_gl_get_last_gpu_ms(void) {
    return g_state.last_gpu_ms;
}
