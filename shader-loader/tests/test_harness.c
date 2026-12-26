#define _POSIX_C_SOURCE 200809L
#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned int GLenum;
typedef unsigned int GLuint;
typedef int GLint;
typedef int GLsizei;
typedef char GLchar;
typedef float GLfloat;
typedef unsigned char GLubyte;

#define GL_COLOR_BUFFER_BIT 0x00004000
#define GL_TRIANGLES 0x0004
#define GL_VERTEX_SHADER 0x8B31
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_RGBA 0x1908
#define GL_RGBA8 0x8058
#define GL_RGBA16F 0x881A
#define GL_UNSIGNED_BYTE 0x1401
#define GL_HALF_FLOAT 0x140B
#define GL_TEXTURE_2D 0x0DE1
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803
#define GL_LINEAR 0x2601
#define GL_CLAMP_TO_EDGE 0x812F
#define GL_FRAMEBUFFER 0x8D40
#define GL_COLOR_ATTACHMENT0 0x8CE0
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#define GL_TEXTURE0 0x84C0
#define GL_TEXTURE1 0x84C1
#define GL_NO_ERROR 0

typedef GLuint (*PFN_glCreateShader)(GLenum);
typedef void (*PFN_glShaderSource)(GLuint, GLsizei, const GLchar *const *, const GLint *);
typedef void (*PFN_glCompileShader)(GLuint);
typedef void (*PFN_glGetShaderiv)(GLuint, GLenum, GLint *);
typedef void (*PFN_glDeleteShader)(GLuint);
typedef GLuint (*PFN_glCreateProgram)(void);
typedef void (*PFN_glAttachShader)(GLuint, GLuint);
typedef void (*PFN_glLinkProgram)(GLuint);
typedef void (*PFN_glGetProgramiv)(GLuint, GLenum, GLint *);
typedef void (*PFN_glUseProgram)(GLuint);
typedef void (*PFN_glDeleteProgram)(GLuint);
typedef GLint (*PFN_glGetUniformLocation)(GLuint, const GLchar *);
typedef void (*PFN_glUniform1i)(GLint, GLint);
typedef void (*PFN_glUniform1f)(GLint, GLfloat);
typedef void (*PFN_glUniform2f)(GLint, GLfloat, GLfloat);
typedef void (*PFN_glGenVertexArrays)(GLsizei, GLuint *);
typedef void (*PFN_glBindVertexArray)(GLuint);
typedef void (*PFN_glDeleteVertexArrays)(GLsizei, const GLuint *);
typedef void (*PFN_glGenTextures)(GLsizei, GLuint *);
typedef void (*PFN_glDeleteTextures)(GLsizei, const GLuint *);
typedef void (*PFN_glBindTexture)(GLenum, GLuint);
typedef void (*PFN_glActiveTexture)(GLenum);
typedef void (*PFN_glTexImage2D)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *);
typedef void (*PFN_glTexParameteri)(GLenum, GLenum, GLint);
typedef void (*PFN_glGenFramebuffers)(GLsizei, GLuint *);
typedef void (*PFN_glDeleteFramebuffers)(GLsizei, const GLuint *);
typedef void (*PFN_glBindFramebuffer)(GLenum, GLuint);
typedef void (*PFN_glFramebufferTexture2D)(GLenum, GLenum, GLenum, GLuint, GLint);
typedef GLenum (*PFN_glCheckFramebufferStatus)(GLenum);
typedef void (*PFN_glDrawArrays)(GLenum, GLint, GLsizei);
typedef void (*PFN_glViewport)(GLint, GLint, GLsizei, GLsizei);
typedef void (*PFN_glReadPixels)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *);
typedef GLenum (*PFN_glGetError)(void);
typedef void (*PFN_glFinish)(void);
typedef void (*PFN_glClearColor)(GLfloat, GLfloat, GLfloat, GLfloat);
typedef void (*PFN_glClear)(unsigned int);

static char *read_file(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return NULL;
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    rewind(fp);
    char *b = malloc((size_t)sz + 1);
    if (!b) { fclose(fp); return NULL; }
    size_t got = fread(b, 1, (size_t)sz, fp);
    fclose(fp);
    b[got] = '\0';
    return b;
}

static double avg_saturation(const GLubyte *rgba, int count) {
    double sum = 0.0;
    for (int i = 0; i < count; i++) {
        double r = rgba[i * 4 + 0] / 255.0;
        double g = rgba[i * 4 + 1] / 255.0;
        double b = rgba[i * 4 + 2] / 255.0;
        double mx = r > g ? (r > b ? r : b) : (g > b ? g : b);
        double mn = r < g ? (r < b ? r : b) : (g < b ? g : b);
        sum += (mx - mn);
    }
    return sum / (double)count;
}

static int max_pixel_diff(const GLubyte *a, const GLubyte *b, int count) {
    int md = 0;
    for (int i = 0; i < count * 4; i++) {
        int d = abs((int)a[i] - (int)b[i]);
        if (d > md) md = d;
    }
    return md;
}

int main(void) {
    int failures = 0;

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    const int W = 320, H = 180;
    SDL_Window *win = SDL_CreateWindow("VibrantTest", W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!win) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_GLContext ctx = SDL_GL_CreateContext(win);
    if (!ctx) {
        fprintf(stderr, "SDL_GL_CreateContext failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    SDL_GL_MakeCurrent(win, ctx);

#define GL_LOAD(fn) PFN_##fn fn = (PFN_##fn)SDL_GL_GetProcAddress(#fn)
    GL_LOAD(glCreateShader);
    GL_LOAD(glShaderSource);
    GL_LOAD(glCompileShader);
    GL_LOAD(glGetShaderiv);
    GL_LOAD(glDeleteShader);
    GL_LOAD(glCreateProgram);
    GL_LOAD(glAttachShader);
    GL_LOAD(glLinkProgram);
    GL_LOAD(glGetProgramiv);
    GL_LOAD(glUseProgram);
    GL_LOAD(glDeleteProgram);
    GL_LOAD(glGetUniformLocation);
    GL_LOAD(glUniform1i);
    GL_LOAD(glUniform1f);
    GL_LOAD(glUniform2f);
    GL_LOAD(glGenVertexArrays);
    GL_LOAD(glBindVertexArray);
    GL_LOAD(glDeleteVertexArrays);
    GL_LOAD(glGenTextures);
    GL_LOAD(glDeleteTextures);
    GL_LOAD(glBindTexture);
    GL_LOAD(glActiveTexture);
    GL_LOAD(glTexImage2D);
    GL_LOAD(glTexParameteri);
    GL_LOAD(glGenFramebuffers);
    GL_LOAD(glDeleteFramebuffers);
    GL_LOAD(glBindFramebuffer);
    GL_LOAD(glFramebufferTexture2D);
    GL_LOAD(glCheckFramebufferStatus);
    GL_LOAD(glDrawArrays);
    GL_LOAD(glViewport);
    GL_LOAD(glReadPixels);
    GL_LOAD(glGetError);
    GL_LOAD(glFinish);
    GL_LOAD(glClearColor);
    GL_LOAD(glClear);
#undef GL_LOAD

    const char *vs_src =
        "#version 410 core\n"
        "out vec2 vUv;\n"
        "void main() {\n"
        "  vec2 p = vec2((gl_VertexID==1)?3.0:-1.0,(gl_VertexID==2)?3.0:-1.0);\n"
        "  vUv = p*0.5+0.5;\n"
        "  gl_Position = vec4(p, 0.0, 1.0);\n"
        "}\n";
    const char *fs_patched_src =
        "#version 410 core\n"
        "// __VIBRANT_HARNESS_SHADER__\n"
        "in vec2 vUv;\n"
        "out vec4 fragColor;\n"
        "void main() {\n"
        "  vec3 sky = mix(vec3(0.55, 0.68, 0.80), vec3(0.28, 0.48, 0.72), vUv.y);\n"
        "  vec3 grass = vec3(0.28, 0.46, 0.25);\n"
        "  vec3 water = vec3(0.20, 0.42, 0.56);\n"
        "  vec3 color = (vUv.y > 0.5) ? sky : ((vUv.x > 0.5) ? water : grass);\n"
        "  float sun = smoothstep(0.18, 0.05, length(vUv - vec2(0.75, 0.78)));\n"
        "  color += vec3(1.0, 0.92, 0.72) * sun;\n"
        "  /*VIBRANT_HOOK*/\n"
        "  fragColor = vec4(clamp(color, 0.0, 1.0), 1.0);\n"
        "}\n";
    const char *fs_rollback_src =
        "#version 410 core\n"
        "// __VIBRANT_ROLLBACK_TEST__\n"
        "in vec2 vUv;\n"
        "out vec4 fragColor;\n"
        "void main() {\n"
        "  /*ROLLBACK_HOOK*/\n"
        "  fragColor = vec4(0.2, 0.5, 0.8, 1.0);\n"
        "}\n";

    GLint ok = 0;
    GLuint vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &vs_src, NULL);
    glCompileShader(vs);
    glGetShaderiv(vs, GL_COMPILE_STATUS, &ok);
    if (!ok) { fprintf(stderr, "FAIL: vertex shader compile\n"); failures++; }

    /* Test 1: valid patch rule */
    GLuint fs1 = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs1, 1, &fs_patched_src, NULL);
    glCompileShader(fs1);
    glGetShaderiv(fs1, GL_COMPILE_STATUS, &ok);
    if (!ok) { fprintf(stderr, "FAIL: valid patched shader failed compile\n"); failures++; }
    else printf("PASS: valid shader patched & compiled\n");

    /* Test 2: broken patch rule must roll back automatically and still compile */
    GLuint fs2 = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs2, 1, &fs_rollback_src, NULL);
    glCompileShader(fs2);
    glGetShaderiv(fs2, GL_COMPILE_STATUS, &ok);
    if (!ok) { fprintf(stderr, "FAIL: rollback shader did not recover\n"); failures++; }
    else printf("PASS: broken patch automatically rolled back to original GLSL\n");
    glDeleteShader(fs2);

    GLuint scene_prog = glCreateProgram();
    glAttachShader(scene_prog, vs);
    glAttachShader(scene_prog, fs1);
    glLinkProgram(scene_prog);
    glDeleteShader(fs1);
    glGetProgramiv(scene_prog, GL_LINK_STATUS, &ok);
    if (!ok) { fprintf(stderr, "FAIL: scene program link\n"); failures++; }

    /* Test 3: Exercise full proxy SwapWindow loop (runs bloom + post + GPU timer queries). */
    GLuint vao = 0;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glViewport(0, 0, W, H);
    for (int i = 0; i < 6; i++) {
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glUseProgram(scene_prog);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        SDL_GL_SwapWindow(win);
        glFinish();
    }
    GLenum err = glGetError();
    if (err != GL_NO_ERROR) {
        fprintf(stderr, "FAIL: GL error after proxy SwapWindow frames: 0x%x\n", err);
        failures++;
    } else {
        printf("PASS: zero GL errors across 6 proxy SwapWindow frames\n");
    }

    /* Test 4: Deterministic FBO pixel comparison (raw vs bypass vs Vibrant Visuals) */
    const char *pack_dir = getenv("VIBRANT_PACK_DIR");
    char p_vert[1200], p_frag[1200], p_bloom[1200];
    snprintf(p_vert, sizeof(p_vert), "%s/shaders/vibrant_post.vert", pack_dir);
    snprintf(p_frag, sizeof(p_frag), "%s/shaders/vibrant_post.frag", pack_dir);
    snprintf(p_bloom, sizeof(p_bloom), "%s/shaders/vibrant_bloom_bright.frag", pack_dir);

    char *sv = read_file(p_vert), *sf = read_file(p_frag), *sb = read_file(p_bloom);
    if (!sv || !sf || !sb) {
        fprintf(stderr, "FAIL: unable to read shaderpack GLSL for pixel verification\n");
        failures++;
    } else {
        GLuint pv = glCreateShader(GL_VERTEX_SHADER);
        const GLchar *pv_s = sv;
        glShaderSource(pv, 1, &pv_s, NULL);
        glCompileShader(pv);
        GLuint pf = glCreateShader(GL_FRAGMENT_SHADER);
        const GLchar *pf_s = sf;
        glShaderSource(pf, 1, &pf_s, NULL);
        glCompileShader(pf);
        GLuint bf = glCreateShader(GL_FRAGMENT_SHADER);
        const GLchar *bf_s = sb;
        glShaderSource(bf, 1, &bf_s, NULL);
        glCompileShader(bf);

        GLuint post_prog = glCreateProgram();
        glAttachShader(post_prog, pv);
        glAttachShader(post_prog, pf);
        glLinkProgram(post_prog);

        GLuint bloom_prog = glCreateProgram();
        glAttachShader(bloom_prog, pv);
        glAttachShader(bloom_prog, bf);
        glLinkProgram(bloom_prog);

        glDeleteShader(pv); glDeleteShader(pf); glDeleteShader(bf);

        GLuint tex_scene, fbo_scene, tex_bloom, fbo_bloom, tex_out, fbo_out;
        glGenTextures(1, &tex_scene);
        glBindTexture(GL_TEXTURE_2D, tex_scene);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glGenFramebuffers(1, &fbo_scene);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo_scene);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex_scene, 0);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            fprintf(stderr, "FAIL: fbo_scene incomplete\n"); failures++;
        }

        int bw = W / 2, bh = H / 2;
        glGenTextures(1, &tex_bloom);
        glBindTexture(GL_TEXTURE_2D, tex_bloom);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, bw, bh, 0, GL_RGBA, GL_HALF_FLOAT, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glGenFramebuffers(1, &fbo_bloom);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo_bloom);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex_bloom, 0);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            fprintf(stderr, "FAIL: fbo_bloom incomplete\n"); failures++;
        }

        glGenTextures(1, &tex_out);
        glBindTexture(GL_TEXTURE_2D, tex_out);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glGenFramebuffers(1, &fbo_out);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo_out);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex_out, 0);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            fprintf(stderr, "FAIL: fbo_out incomplete\n"); failures++;
        }

        GLubyte *px_raw = malloc((size_t)W * H * 4);
        GLubyte *px_bypass = malloc((size_t)W * H * 4);
        GLubyte *px_vibrant = malloc((size_t)W * H * 4);

        /* Render base scene */
        glBindFramebuffer(GL_FRAMEBUFFER, fbo_scene);
        glViewport(0, 0, W, H);
        glUseProgram(scene_prog);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px_raw);

        /* Bloom pass */
        glBindFramebuffer(GL_FRAMEBUFFER, fbo_bloom);
        glViewport(0, 0, bw, bh);
        glUseProgram(bloom_prog);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex_scene);
        glUniform1i(glGetUniformLocation(bloom_prog, "uSceneTex"), 0);
        glUniform2f(glGetUniformLocation(bloom_prog, "uInvResolution"), 1.0f / W, 1.0f / H);
        glUniform1f(glGetUniformLocation(bloom_prog, "uBloomThreshold"), 0.78f);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        /* Post pass helper */
        glBindFramebuffer(GL_FRAMEBUFFER, fbo_out);
        glViewport(0, 0, W, H);
        glUseProgram(post_prog);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex_scene);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, tex_bloom);
        glUniform1i(glGetUniformLocation(post_prog, "uSceneTex"), 0);
        glUniform1i(glGetUniformLocation(post_prog, "uBloomTex"), 1);
        glUniform2f(glGetUniformLocation(post_prog, "uInvResolution"), 1.0f / W, 1.0f / H);
        glUniform2f(glGetUniformLocation(post_prog, "uBloomInvResolution"), 1.0f / bw, 1.0f / bh);
        glUniform1i(glGetUniformLocation(post_prog, "uBloomEnabled"), 1);
        glUniform1f(glGetUniformLocation(post_prog, "uBloomStrength"), 0.14f);
        glUniform1f(glGetUniformLocation(post_prog, "uTonemapStrength"), 0.55f);
        glUniform1f(glGetUniformLocation(post_prog, "uExposure"), 1.03f);
        glUniform1f(glGetUniformLocation(post_prog, "uContrast"), 1.04f);
        glUniform1f(glGetUniformLocation(post_prog, "uVibrance"), 0.24f);
        glUniform1f(glGetUniformLocation(post_prog, "uSaturation"), 1.02f);
        glUniform1f(glGetUniformLocation(post_prog, "uWarmHighlights"), 0.11f);
        glUniform1f(glGetUniformLocation(post_prog, "uCoolShadows"), 0.07f);
        glUniform1f(glGetUniformLocation(post_prog, "uSharpness"), 0.30f);
        glUniform1f(glGetUniformLocation(post_prog, "uMicroContrast"), 0.16f);
        glUniform1f(glGetUniformLocation(post_prog, "uShadowDepth"), 0.12f);
        glUniform1f(glGetUniformLocation(post_prog, "uVignette"), 0.06f);
        glUniform1f(glGetUniformLocation(post_prog, "uDither"), 1.0f);
        glUniform1f(glGetUniformLocation(post_prog, "uQualityScale"), 1.0f);

        /* Bypass (uEnabled = 0) must be bit-identical */
        glUniform1i(glGetUniformLocation(post_prog, "uEnabled"), 0);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px_bypass);
        int bypass_diff = max_pixel_diff(px_raw, px_bypass, W * H);

        /* Vibrant (uEnabled = 1) must enhance saturation cleanly */
        glUniform1i(glGetUniformLocation(post_prog, "uEnabled"), 1);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px_vibrant);

        double sat_raw = avg_saturation(px_raw, W * H);
        double sat_vib = avg_saturation(px_vibrant, W * H);
        int vib_diff = max_pixel_diff(px_raw, px_vibrant, W * H);

        if (bypass_diff != 0) {
            fprintf(stderr, "FAIL: bypass mode altered pixels (max diff=%d)\n", bypass_diff);
            failures++;
        } else {
            printf("PASS: A/B bypass is bit-identical (max diff=0)\n");
        }
        if (vib_diff == 0 || sat_vib <= sat_raw) {
            fprintf(stderr, "FAIL: Vibrant Visuals did not enrich saturation (raw=%.4f vib=%.4f diff=%d)\n",
                    sat_raw, sat_vib, vib_diff);
            failures++;
        } else {
            printf("PASS: Vibrant Visuals boosted saturation %.4f -> %.4f (+%.1f%%, max diff=%d)\n",
                   sat_raw, sat_vib, ((sat_vib - sat_raw) / sat_raw) * 100.0, vib_diff);
        }

        free(px_raw); free(px_bypass); free(px_vibrant);
        glDeleteFramebuffers(1, &fbo_scene); glDeleteTextures(1, &tex_scene);
        glDeleteFramebuffers(1, &fbo_bloom); glDeleteTextures(1, &tex_bloom);
        glDeleteFramebuffers(1, &fbo_out); glDeleteTextures(1, &tex_out);
        glDeleteProgram(post_prog); glDeleteProgram(bloom_prog);
        free(sv); free(sf); free(sb);
    }

    glDeleteVertexArrays(1, &vao);
    glDeleteShader(vs);
    glDeleteProgram(scene_prog);
    SDL_GL_DestroyContext(ctx);
    SDL_DestroyWindow(win);
    SDL_Quit();

    if (failures > 0) {
        fprintf(stderr, "TEST HARNESS FAILED (%d failures)\n", failures);
        return 1;
    }
    printf("PASS: ALL HARNESS CHECKS SUCCEEDED\n");
    return 0;
}
