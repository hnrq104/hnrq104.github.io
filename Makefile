RAYLIB_VERSION = 6.2
RAYLIB_SHA256  = 5f77e0cc3f92de2c932e8b69c0b5adfe6d4afde1d313ee075133a5a3ca92e76c
RAYLIB_WEB     = vendor/raylib-$(RAYLIB_VERSION)_webassembly
RAYLIB_URL     = https://github.com/raysan5/raylib/releases/download/$(RAYLIB_VERSION)/raylib-$(RAYLIB_VERSION)_webassembly.zip

CFLAGS = -std=gnu11 -Wall -Wextra

.PHONY: web native run serve clean

web: site/aquario.js

site/aquario.js: src/main.c src/cells.h Makefile | $(RAYLIB_WEB)
	emcc $< -o $@ $(CFLAGS) -Oz -flto -I$(RAYLIB_WEB)/include \
		$(RAYLIB_WEB)/lib/libraylib.web.a \
		-sUSE_GLFW=3 -sENVIRONMENT=web

# Desktop window, for quick iteration
native: build/aquario

build/aquario: src/main.c src/cells.h Makefile
	mkdir -p build
	$(CC) $< -o $@ $(CFLAGS) -O2 $$(pkg-config --cflags --libs raylib)

run: native
	./build/aquario

serve: web
	python3 -m http.server 8000 --bind 127.0.0.1 --directory site

$(RAYLIB_WEB):
	mkdir -p vendor
	curl -sSfL -o vendor/raylib.zip $(RAYLIB_URL)
	echo "$(RAYLIB_SHA256)  vendor/raylib.zip" | shasum -a 256 -c -
	unzip -q vendor/raylib.zip -d vendor
	rm vendor/raylib.zip

clean:
	rm -rf build site/aquario.js site/aquario.wasm
