CC := gcc
CFLAGS := -std=c11 -O2 -Wall -Wextra -Werror -fPIC
LDFLAGS := -shared -Wl,-soname,libSDL3.so -Wl,--no-undefined
LDLIBS := -ldl -lpthread -lm

HYTALE_CLIENT_FLATPAK := $(HOME)/.var/app/com.hypixel.HytaleLauncher/data/Hytale/install/release/package/game/latest/Client
HYTALE_CLIENT_NATIVE := $(HOME)/.local/share/Hytale/install/release/package/game/latest/Client

ifeq ($(TARGET_SDL3),)
  ifneq ($(wildcard $(HYTALE_CLIENT_FLATPAK)/libSDL3.vibrant-original.so),)
    TARGET_SDL3 := $(HYTALE_CLIENT_FLATPAK)/libSDL3.vibrant-original.so
  else ifneq ($(wildcard $(HYTALE_CLIENT_FLATPAK)/libSDL3.so),)
    TARGET_SDL3 := $(HYTALE_CLIENT_FLATPAK)/libSDL3.so
  else ifneq ($(wildcard $(HYTALE_CLIENT_NATIVE)/libSDL3.vibrant-original.so),)
    TARGET_SDL3 := $(HYTALE_CLIENT_NATIVE)/libSDL3.vibrant-original.so
  else ifneq ($(wildcard $(HYTALE_CLIENT_NATIVE)/libSDL3.so),)
    TARGET_SDL3 := $(HYTALE_CLIENT_NATIVE)/libSDL3.so
  else
    TARGET_SDL3 := /usr/lib/libSDL3.so.0
  endif
endif

SYSTEM_SDL3 := /usr/lib/libSDL3.so.0
CORE_SRCS := src/vibrant_log.c src/vibrant_config.c src/vibrant_shader_patcher.c src/vibrant_gl.c src/sdl3_proxy.c
PACK_DIR := $(abspath ../shaderpacks/vibrant_visuals)

.PHONY: all clean check-shaders check-abi test

all: build/libSDL3.so

build/gen/gen_sdl3_stubs.S build/gen/gen_sdl3_syms.c build/gen/gen_sdl3.ver build/gen/gen_sdl3_count.h: tools/gen_proxy_stubs.py $(TARGET_SDL3)
	python3 tools/gen_proxy_stubs.py --target "$(TARGET_SDL3)" --out-dir build/gen

build/libSDL3.so: $(CORE_SRCS) build/gen/gen_sdl3_stubs.S build/gen/gen_sdl3_syms.c build/gen/gen_sdl3.ver build/gen/gen_sdl3_count.h
	$(CC) $(CFLAGS) -Ibuild/gen $(CORE_SRCS) build/gen/gen_sdl3_syms.c build/gen/gen_sdl3_stubs.S \
		$(LDFLAGS) -Wl,--version-script=build/gen/gen_sdl3.ver -o $@ $(LDLIBS)
	@echo "Built $@ against export table of $(TARGET_SDL3)"

check-shaders:
	glslangValidator -S vert $(PACK_DIR)/shaders/vibrant_post.vert
	glslangValidator -S frag $(PACK_DIR)/shaders/vibrant_bloom_bright.frag
	glslangValidator -S frag $(PACK_DIR)/shaders/vibrant_post.frag
	@echo "All GLSL shaders passed glslangValidator."

check-abi: build/libSDL3.so
	@echo "=== NEEDED ==="
	@readelf -d build/libSDL3.so | grep NEEDED
	@echo "=== SONAME ==="
	@readelf -d build/libSDL3.so | grep SONAME
	@echo "=== HIGHEST GLIBC SYMBOL VERSION ==="
	@objdump -T build/libSDL3.so | grep -oE 'GLIBC_[0-9]+\.[0-9]+(\.[0-9]+)?' | sort -Vu | tail -n 5
	@echo "=== EXPORT COUNT ==="
	@nm -D --defined-only build/libSDL3.so | wc -l

build/test/gen/gen_sdl3_stubs.S build/test/gen/gen_sdl3_syms.c build/test/gen/gen_sdl3.ver build/test/gen/gen_sdl3_count.h: tools/gen_proxy_stubs.py $(SYSTEM_SDL3)
	python3 tools/gen_proxy_stubs.py --target "$(SYSTEM_SDL3)" --out-dir build/test/gen

build/test/libSDL3.so: $(CORE_SRCS) build/test/gen/gen_sdl3_stubs.S build/test/gen/gen_sdl3_syms.c build/test/gen/gen_sdl3.ver build/test/gen/gen_sdl3_count.h
	$(CC) $(CFLAGS) -Ibuild/test/gen $(CORE_SRCS) build/test/gen/gen_sdl3_syms.c build/test/gen/gen_sdl3_stubs.S \
		$(LDFLAGS) -Wl,--version-script=build/test/gen/gen_sdl3.ver -o $@ $(LDLIBS)

build/test/test_harness: tests/test_harness.c build/test/libSDL3.so
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror tests/test_harness.c \
		-Lbuild/test -Wl,-rpath,'$$ORIGIN' -l:libSDL3.so -o $@ -lm

test: check-shaders build/test/test_harness
	@rm -rf build/test/dump build/test/vibrant_test.log build/test/config_run
	@mkdir -p build/test/config_run
	@cp -r $(PACK_DIR)/* build/test/config_run/
	@sed -i 's/dump_shaders = 0/dump_shaders = 1/' build/test/config_run/config.ini
	@sed -i 's/swap_post = 0/swap_post = 1/' build/test/config_run/config.ini
	@mkdir -p build/test/config_run/patches/snippets
	@printf 'color.rgb *= vec3(1.10, 1.05, 0.96);\n' > build/test/config_run/patches/snippets/harness_tint.glsl
	@printf '[vibrant_test_rule]\nenabled = 1\nmatch = __VIBRANT_HARNESS_SHADER__\ntarget = /*VIBRANT_HOOK*/\nreplace_file = snippets/harness_tint.glsl\n' > build/test/config_run/patches/hytale_deferred.rules
	@printf '[broken_rollback_test]\nenabled = 1\nmatch = __VIBRANT_ROLLBACK_TEST__\ntarget = /*ROLLBACK_HOOK*/\nreplace = THIS_IS_INVALID_GLSL(((\n' > build/test/config_run/patches/rollback_test.rules
	VIBRANT_REAL_SDL3=$(SYSTEM_SDL3) \
	VIBRANT_PACK_DIR=$(abspath build/test/config_run) \
	VIBRANT_LOG_PATH=$(abspath build/test/vibrant_test.log) \
	./build/test/test_harness
	@echo "=== VERIFY ROLLBACK & DUMP IN LOG ==="
	@grep -q "Applied patch rule 'vibrant_test_rule'" build/test/vibrant_test.log
	@grep -q "rolling back to original GLSL" build/test/vibrant_test.log
	@grep -q "Loaded Vibrant Visuals GLSL programs cleanly" build/test/vibrant_test.log
	@echo "PASS: log confirms patch, automatic rollback, and shader compilation"
	@echo "=== PROXY LOG ==="
	@cat build/test/vibrant_test.log

clean:
	rm -rf build
