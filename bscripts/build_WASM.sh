#!/bin/bash
set -eo pipefail

source ~/emsdk/emsdk_env.sh

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR/.."
ROOT_DIR="$(pwd)"
. "$SCRIPT_DIR/deps.lock"

cl()("$@" 2>&1>&3 | sed $'s,.*,\e[31m&\e[m,'>&2)3>&1

CACHE_SCHEMA_VERSION="1"
EMCC_VERSION="$(emcc --version | head -n1)"
CACHE_ENV_KEY="${CACHE_SCHEMA_VERSION}|${EMCC_VERSION}"
ZLIB_MINIZIP_REF="v1.2.8"

download() {
	local url="$1"
	local dest="$2"
	if [ ! -s "$dest" ]; then
		mkdir -p "$(dirname "$dest")"
		rm -f "$dest.part"
		cl curl -fsSL --retry 3 -o "$dest.part" "$url"
		mv "$dest.part" "$dest"
	fi
}

download_verified() {
	local url="$1"
	local dest="$2"
	local sha256="$3"
	download "$url" "$dest"
	if ! echo "$sha256  $dest" | sha256sum -c - >/dev/null 2>&1; then
		echo "Checksum mismatch for $dest" >&2
		rm -f "$dest"
		exit 1
	fi
}

cache_matches() {
	local stamp="$1"
	local key="$2"
	shift 2
	if [ ! -f "$stamp" ] || [ "$(cat "$stamp" 2>/dev/null)" != "$key" ]; then
		return 1
	fi
	local path
	for path in "$@"; do
		if [ ! -e "$path" ]; then
			return 1
		fi
	done
	return 0
}

save_cache_key() {
	local stamp="$1"
	local key="$2"
	mkdir -p "$(dirname "$stamp")"
	printf '%s\n' "$key" > "$stamp"
}

prepare_git_source() {
	local url="$1"
	local dir="$2"
	local ref="${3:?pinned ref required}"
	local marker="$dir/.wasm_source_ref"

	if [ -d "$dir/.git" ] && [ -f "$marker" ]; then
		local saved_ref saved_head current_head
		saved_ref="$(sed -n '1p' "$marker")"
		saved_head="$(sed -n '2p' "$marker")"
		current_head="$(git -C "$dir" rev-parse HEAD 2>/dev/null || true)"
		if [ "$saved_ref" = "$ref" ] && [ -n "$current_head" ] && [ "$saved_head" = "$current_head" ]; then
			git -C "$dir" remote set-url origin "$url"
			echo -e "\033[1;32m   $dir cached ($ref)\033[0m"
			return 0
		fi
	fi

	if [ ! -d "$dir/.git" ]; then
		mkdir -p "$dir"
		git -C "$dir" init -q
		git -C "$dir" remote add origin "$url"
	fi
	git -C "$dir" remote set-url origin "$url"
	cl git -C "$dir" fetch --depth 1 origin "$ref"
	cl git -C "$dir" checkout -f -q FETCH_HEAD
	git -C "$dir" clean -fdxq
	printf '%s\n%s\n' "$ref" "$(git -C "$dir" rev-parse HEAD)" > "$marker"
}

build_glib_variant() {
	local target="$1"
	local pthread="$2"
	local deps_dir="$3"
	local cross_file="$4"
	local stamp="$5"
	local cache_key

	cache_key="${CACHE_ENV_KEY}|glib=${GLIB_VERSION}:${GLIB_SHA256}:${GLIB_WASM_PATCH_REF}"
	cache_key+="|libffi=${LIBFFI_VERSION}:${LIBFFI_SHA256}:${LIBFFI_WASM_PATCH_REF}"
	cache_key+="|zlib=${ZLIB_VERSION}:${ZLIB_SHA256}"
	cache_key+="|pthread=${pthread}|cross=$(sha256sum "$cross_file" | awk '{print $1}')"

	if cache_matches "$stamp" "$cache_key" \
		"$target/lib/libglib-2.0.a" \
		"$target/lib/libgobject-2.0.a" \
		"$target/lib/libgio-2.0.a" \
		"$target/lib/libgmodule-2.0.a" \
		"$target/lib/libgthread-2.0.a" \
		"$target/lib/libffi.a" \
		"$target/lib/libz.a" \
		"$target/lib/pkgconfig/glib-2.0.pc" \
		"$target/include/glib-2.0/glib.h"; then
		echo -e "\033[1;32m   glib $(basename "$target") cached\033[0m"
		return 0
	fi

	rm -rf "$deps_dir" "$target"
	mkdir -p "$deps_dir/zlib" "$deps_dir/ffi" "$deps_dir/glib" "$target"

	(
		export CFLAGS="-O3 -s USE_PTHREADS=$pthread"
		export CXXFLAGS="$CFLAGS"
		export LDFLAGS="-L$target/lib -O3 -sWASM_BIGINT"
		export CPATH="$target/include"
		export PKG_CONFIG_PATH="$target/lib/pkgconfig"
		export EM_PKG_CONFIG_PATH="$PKG_CONFIG_PATH"
		export CHOST="wasm32-unknown-linux"
		export MAKEFLAGS="-j$(nproc)"
		export PKG_CONFIG="pkg-config --static"

		tar -xJf "$ZLIB_TAR" -C "$deps_dir/zlib" --strip-components=1
		cd "$deps_dir/zlib"
		cl emconfigure ./configure --prefix="$target" --static
		cl make install

		tar -xzf "$LIBFFI_TAR" -C "$deps_dir/ffi" --strip-components=1
		cd "$deps_dir/ffi"
		cl patch -p1 -i "$LIBFFI_PATCH"
		cl autoreconf -fiv
		# Compile without -fexceptions
		sed -i 's/ -fexceptions//g' configure
		cl emconfigure ./configure --host="$CHOST" --prefix="$target" --enable-static --disable-shared --disable-dependency-tracking \
			--disable-builddir --disable-multi-os-directory --disable-raw-api --disable-structs --disable-docs
		cl make -j"$(nproc)"
		cl make install SUBDIRS='include'

		tar -xJf "$GLIB_TAR" -C "$deps_dir/glib" --strip-components=1
		cd "$deps_dir/glib"
		cl patch -p1 -i "$GLIB_PATCH"
		cl meson setup _build --prefix="$target" --cross-file="$cross_file" --default-library=static --buildtype=release \
			--force-fallback-for=pcre2,gvdb -Dselinux=disabled -Dxattr=false -Dlibmount=disabled -Dnls=disabled \
			-Dtests=false -Dglib_assert=false -Dglib_checks=false
		cl meson install -C _build --tag devel
	)

	save_cache_key "$stamp" "$cache_key"
}

build_gpsim_variant() {
	local target="$1"
	local pthread="$2"
	local stamp="$3"
	local glib_stamp="$4"
	local glib_key cache_key

	glib_key="$(cat "$glib_stamp" 2>/dev/null || true)"
	cache_key="${CACHE_ENV_KEY}|gpsim=${GPSIM_SHA256}|glib=${glib_key}|pthread=${pthread}"

	if cache_matches "$stamp" "$cache_key" \
		"$target/lib/libgpsim.a" \
		"$target/include/gpsim/pic-processor.h"; then
		echo -e "\033[1;32m   gpsim $(basename "$target") cached\033[0m"
		return 0
	fi

	(
		cd "$GPSIM_SRC"
		if [ -f Makefile ]; then
			make distclean >/dev/null 2>&1 || true
		fi
		cl emconfigure ./configure --disable-shared --disable-gui \
			PKG_CONFIG_PATH="$target/lib/pkgconfig" \
			CXXFLAGS="-s USE_PTHREADS=0" CFLAGS="-s USE_PTHREADS=0"
		if [ "$pthread" = "1" ]; then
			find . -type f -name 'Makefile' -exec sed -i 's/PTHREADS=0/PTHREADS=1/g' {} \;
		fi
		cl make -C src -j"$(nproc)"
		cl cp src/.libs/libgpsim.a "$target/lib/"
		rm -rf "$target/include/gpsim"
		mkdir -p "$target/include/gpsim"
		cp src/*.h "$target/include/gpsim/"
	)

	save_cache_key "$stamp" "$cache_key"
}

source_tree_hash() {
	(
		cd "$ROOT_DIR"
		find VERSION src share -type f \
			! -name '*.o' \
			! -name '*.a' \
			! -path 'src/wasm/html/picsimlab_wasm.*' \
			! -path 'src/wasm/html/picsimlab_mt.*' \
			! -path 'src/wasm/html/picsimlab.data' \
			! -path 'src/wasm/html/picsimlab.html' \
			! -path 'src/picsimlab' \
			! -path 'src/picsimlab.html' \
			! -path 'src/picsimlab_*.html' \
			! -path 'src/picsimlab_*.js' \
			! -path 'src/picsimlab_*.wasm' \
			! -path 'src/picsimlab_*.data' \
			-print0 | LC_ALL=C sort -z | xargs -0 sha256sum | sha256sum | awk '{print $1}'
	)
}

deps_cache_hash() {
	(
		for stamp in "$STAMP_DIR"/*.key; do
			[ -f "$stamp" ] || continue
			[ "$(basename "$stamp")" = "picsimlab.key" ] && continue
			printf '%s\n' "$(basename "$stamp"):$(cat "$stamp")"
		done | LC_ALL=C sort | sha256sum | awk '{print $1}'
	)
}

mkdir -p build_all
cd build_all
BUILD_DIR="$PWD"
STAMP_DIR="$BUILD_DIR/.wasm_stamps"
mkdir -p "$STAMP_DIR"
echo -e "\033[1;32m ---------------------- download deps -------------------------------------\033[0m"
prepare_git_source "$PICSIM_REPO" picsim "$PICSIM_REF"
prepare_git_source "$LX_RAD_SDL3_REPO" lxrad_sdl3 "$LX_RAD_SDL3_REF"
prepare_git_source "$SIMAVR_REPO" simavr "$SIMAVR_REF"
prepare_git_source "$UCSIM_REPO" uCsim_picsimlab "$UCSIM_REF"
prepare_git_source "$LUNASVG_REPO" lunasvg "$LUNASVG_REF"
prepare_git_source "https://github.com/madler/zlib" zlib-master "$ZLIB_MINIZIP_REF"

GLIB_DIR="$BUILD_DIR/glib_js"
DOWNLOAD_DIR="$BUILD_DIR/downloads"
mkdir -p "$GLIB_DIR" "$DOWNLOAD_DIR"
ZLIB_TAR="$DOWNLOAD_DIR/zlib-${ZLIB_VERSION}.tar.xz"
LIBFFI_TAR="$DOWNLOAD_DIR/libffi-${LIBFFI_VERSION}.tar.gz"
GLIB_TAR="$DOWNLOAD_DIR/glib-${GLIB_VERSION}.tar.xz"
LIBFFI_PATCH="$DOWNLOAD_DIR/libffi-${LIBFFI_VERSION}-wasm.patch"
GLIB_PATCH="$DOWNLOAD_DIR/glib-${GLIB_VERSION}-wasm.patch"
GPSIM_ARCHIVE="$DOWNLOAD_DIR/$GPSIM_TAR"
download_verified "https://github.com/madler/zlib/releases/download/v${ZLIB_VERSION}/zlib-${ZLIB_VERSION}.tar.xz" "$ZLIB_TAR" "$ZLIB_SHA256"
download_verified "https://github.com/libffi/libffi/releases/download/v${LIBFFI_VERSION}/libffi-${LIBFFI_VERSION}.tar.gz" "$LIBFFI_TAR" "$LIBFFI_SHA256"
download "https://github.com/libffi/libffi/compare/v${LIBFFI_VERSION}...${LIBFFI_WASM_PATCH_REF}.patch" "$LIBFFI_PATCH"
download_verified "https://download.gnome.org/sources/glib/${GLIB_VERSION%.*}/glib-${GLIB_VERSION}.tar.xz" "$GLIB_TAR" "$GLIB_SHA256"
download "https://github.com/GNOME/glib/compare/${GLIB_VERSION}...${GLIB_WASM_PATCH_REF}.patch" "$GLIB_PATCH"
download "https://sourceforge.net/projects/gpsim/files/gpsim/0.32.0/gpsim-0.32.1.tar.gz/download" "$GPSIM_ARCHIVE"
if ! echo "${GPSIM_SHA256}  $GPSIM_ARCHIVE" | sha256sum -c - >/dev/null 2>&1; then
	echo "Checksum mismatch for $GPSIM_ARCHIVE" >&2
	rm -f "$GPSIM_ARCHIVE"
	exit 1
fi

echo -e "\033[1;32m ---------------------- build picsim ------------------------- \033[0m"
if cache_matches "$STAMP_DIR/picsim.key" "picsim|$PICSIM_REF|$CACHE_ENV_KEY" \
	"$BUILD_DIR/picsim/src/libpicsim_js_mt.a" \
	"$BUILD_DIR/picsim/src/libpicsim_js.a" \
	"$BUILD_DIR/picsim/include/picsim"; then
	echo -e "\033[1;32m   picsim cached\033[0m"
else
	(
		cd "$BUILD_DIR/picsim/src"
		cl make clean
		cl make -j"$(nproc)" -f Makefile.WASM_MT
		cl make clean
		cl make -j"$(nproc)" -f Makefile.WASM
	)
	cl ln -sfn ../include/ "$BUILD_DIR/picsim/include/picsim"
	save_cache_key "$STAMP_DIR/picsim.key" "picsim|$PICSIM_REF|$CACHE_ENV_KEY"
fi
echo -e "\033[1;32m ---------------------- build luna svg   --------------------- \033[0m"
if cache_matches "$STAMP_DIR/lunasvg.key" "lunasvg|$LUNASVG_REF|$CACHE_ENV_KEY" \
	"$BUILD_DIR/lunasvg/buildjsmt/liblunasvg.a" \
	"$BUILD_DIR/lunasvg/buildjs/liblunasvg.a"; then
	echo -e "\033[1;32m   lunasvg cached\033[0m"
else
	(
		cd "$BUILD_DIR/lunasvg"
		export CC=emcc
		export CXX=em++
		export CXXFLAGS="-fPIC -s -pthread "
		export CFLAGS="-fPIC -s -pthread "
		cl rm -rf buildjsmt
		cl mkdir buildjsmt
		cd buildjsmt
		cl cmake .. -DBUILD_SHARED_LIBS=OFF -DBUILD_STATIC_LIBS=ON
		cl make -j"$(nproc)"
		cd ..
		export CXXFLAGS="-fPIC"
		export CFLAGS="-fPIC"
		cl rm -rf buildjs
		cl mkdir buildjs
		cd buildjs
		cl cmake .. -DBUILD_SHARED_LIBS=OFF -DBUILD_STATIC_LIBS=ON
		cl make -j"$(nproc)"
	)
	save_cache_key "$STAMP_DIR/lunasvg.key" "lunasvg|$LUNASVG_REF|$CACHE_ENV_KEY"
fi
export CC=emcc
export CXX=em++
export CXXFLAGS="-fPIC"
export CFLAGS="-fPIC"
echo -e "\033[1;32m ---------------------- build minzip     --------------------- \033[0m"
MINIZIP_DIR="$BUILD_DIR/zlib-master/contrib/minizip"
cat <<'EOF' > "$MINIZIP_DIR/Makefile.WASM_MT"
CC=emcc
CFLAGS=-O -I../.. 
CFLAGS+=-pthread

UNZ_OBJS =  unzip.o ioapi.o 
ZIP_OBJS =  zip.o   

.c.o:
	$(CC) -c $(CFLAGS) $*.c

all: miniunz minizip
	emar rcvs minizip_mt.a $(UNZ_OBJS) $(ZIP_OBJS)

miniunz:  $(UNZ_OBJS)
	$(CC) $(CFLAGS) -o $@ $(UNZ_OBJS)

minizip:  $(ZIP_OBJS)
	$(CC) $(CFLAGS) -o $@ $(ZIP_OBJS)

clean:
	rm -f *.o miniunz minizip
EOF
cat <<'EOF' > "$MINIZIP_DIR/Makefile.WASM"
CC=emcc
CFLAGS=-O -I../.. 

UNZ_OBJS =  unzip.o ioapi.o 
ZIP_OBJS =  zip.o   

.c.o:
	$(CC) -c $(CFLAGS) $*.c

all: miniunz minizip
	emar rcvs minizip.a $(UNZ_OBJS) $(ZIP_OBJS)

miniunz:  $(UNZ_OBJS)
	$(CC) $(CFLAGS) -o $@ $(UNZ_OBJS)

minizip:  $(ZIP_OBJS)
	$(CC) $(CFLAGS) -o $@ $(ZIP_OBJS)

clean:
	rm -f *.o miniunz minizip
EOF
if cache_matches "$STAMP_DIR/minizip.key" "minizip|$ZLIB_MINIZIP_REF|$CACHE_ENV_KEY" \
	"$MINIZIP_DIR/minizip_mt.a" \
	"$MINIZIP_DIR/minizip.a"; then
	echo -e "\033[1;32m   minizip cached\033[0m"
else
	rm -f "$MINIZIP_DIR/minizip_mt.a" "$MINIZIP_DIR/minizip.a"
	(
		cd "$MINIZIP_DIR"
		cl make clean
		cl make -j"$(nproc)" -f Makefile.WASM_MT
		cl make clean
		cl make -j"$(nproc)" -f Makefile.WASM
	)
	save_cache_key "$STAMP_DIR/minizip.key" "minizip|$ZLIB_MINIZIP_REF|$CACHE_ENV_KEY"
fi
echo -e "\033[1;32m ---------------------- build lxrad SDL3 --------------------- \033[0m"
LUNASVG_KEY="$(cat "$STAMP_DIR/lunasvg.key" 2>/dev/null || true)"
LXRAD_SDL3_KEY="lxrad_sdl3|$LX_RAD_SDL3_REF|zlib=$ZLIB_MINIZIP_REF|lunasvg=$LUNASVG_KEY|$CACHE_ENV_KEY"
if cache_matches "$STAMP_DIR/lxrad_sdl3.key" "$LXRAD_SDL3_KEY" \
	"$BUILD_DIR/lxrad_sdl3/lib/liblxrad_SDL3_js.a" \
	"$BUILD_DIR/lxrad_sdl3/lib/liblxrad_SDL3_js_mt.a"; then
	echo -e "\033[1;32m   lxrad SDL3 cached\033[0m"
else
	(
		cd "$BUILD_DIR/lxrad_sdl3"
		cl mkdir -p temp
		(
			cd temp
			cl ln -sfn ../../zlib-master zlib-master
		)
		cl ./configure --prefix=/usr
		cd lib
		cl make clean
		cl make -j"$(nproc)" -f Makefile.WASM_MT
		cl make clean
		cl make -j"$(nproc)" -f Makefile.WASM
	)
	save_cache_key "$STAMP_DIR/lxrad_sdl3.key" "$LXRAD_SDL3_KEY"
fi
echo -e "\033[1;32m ---------------------- build simavr ------------------------- \033[0m"
if cache_matches "$STAMP_DIR/simavr.key" "simavr|$SIMAVR_REF|$CACHE_ENV_KEY" \
	"$BUILD_DIR/simavr/simavr/obj-wasm32-unknown-emscripten_mt/libsimavr.a" \
	"$BUILD_DIR/simavr/simavr/obj-wasm32-unknown-emscripten/libsimavr.a"; then
	echo -e "\033[1;32m   simavr cached\033[0m"
else
	(
		cd "$BUILD_DIR/simavr"
		sed -i 's|^mkdir /tmp/stub_include$|mkdir -p /tmp/stub_include|' build_wasm_mt.sh build_wasm.sh
		rm -rf "$BUILD_DIR/simavr/simavr/obj-wasm32-unknown-emscripten" \
			"$BUILD_DIR/simavr/simavr/obj-wasm32-unknown-emscripten_mt"
		cl ./build_wasm_mt.sh
		cl ./build_wasm.sh
	)
	save_cache_key "$STAMP_DIR/simavr.key" "simavr|$SIMAVR_REF|$CACHE_ENV_KEY"
fi
rm -f "$BUILD_DIR/simavr/simavr/sim/simavr"
cl ln -sfn sim "$BUILD_DIR/simavr/simavr/simavr"
echo -e "\033[1;32m ---------------------- build uCsim -------------------------- \033[0m"
if cache_matches "$STAMP_DIR/ucsim.key" "ucsim|$UCSIM_REF|$CACHE_ENV_KEY" \
	"$BUILD_DIR/uCsim_picsimlab/libsim.a" \
	"$BUILD_DIR/uCsim_picsimlab/libcmd.a" \
	"$BUILD_DIR/uCsim_picsimlab/libguitool.a" \
	"$BUILD_DIR/uCsim_picsimlab/libguiucsim.a" \
	"$BUILD_DIR/uCsim_picsimlab/libucsimutil.a" \
	"$BUILD_DIR/uCsim_picsimlab/picsimlab/libucsim.ajs"; then
	echo -e "\033[1;32m   uCsim cached\033[0m"
else
	(
		cd "$BUILD_DIR/uCsim_picsimlab"
		cl ./config_js.sh
		cl make clean
		cl make -j"$(nproc)"
		cd picsimlab
		cl make clean
		cl make -f Makefile.JS
	)
	save_cache_key "$STAMP_DIR/ucsim.key" "ucsim|$UCSIM_REF|$CACHE_ENV_KEY"
fi
cl ln -sfn . "$BUILD_DIR/uCsim_picsimlab/picsimlab/ucsim"
echo -e "\033[1;32m ---------------------- build glib --------------------------- \033[0m"
cat <<'EOF' > "$GLIB_DIR/emscripten-crossfile.meson"
[binaries]
c = 'emcc'
cpp = 'em++'
ld = 'wasm-ld'
ar = 'emar'
ranlib = 'emranlib'
pkgconfig = ['emconfigure', 'pkg-config']

[host_machine]
system = 'emscripten'
cpu_family = 'wasm32'
cpu = 'wasm32'
endian = 'little'
EOF
build_glib_variant "$GLIB_DIR/target" 0 "$GLIB_DIR/deps" "$GLIB_DIR/emscripten-crossfile.meson" "$STAMP_DIR/glib_st.key"
build_glib_variant "$GLIB_DIR/target_mt" 1 "$GLIB_DIR/deps" "$GLIB_DIR/emscripten-crossfile.meson" "$STAMP_DIR/glib_mt.key"
echo -e "\033[1;32m ---------------------- build gpsim -------------------------- \033[0m"
GPSIM_SRC="$BUILD_DIR/gpsim"
GPSIM_SOURCE_KEY="${CACHE_ENV_KEY}|gpsim_source|${GPSIM_SHA256}"
if ! cache_matches "$STAMP_DIR/gpsim_source.key" "$GPSIM_SOURCE_KEY" "$GPSIM_SRC/configure"; then
	rm -rf "$GPSIM_SRC"
	mkdir -p "$GPSIM_SRC"
	cl tar -xzf "$GPSIM_ARCHIVE" -C "$GPSIM_SRC" --strip-components=1
	sed -i 's/as_fn_error \$? "popt not installed: cannot find popt.h" "\$LINENO" 5/:/' "$GPSIM_SRC/configure"
	sed -i 's/as_fn_error \$? "Cannot find readline library" "\$LINENO" 5/:/' "$GPSIM_SRC/configure"
	save_cache_key "$STAMP_DIR/gpsim_source.key" "$GPSIM_SOURCE_KEY"
else
	echo -e "\033[1;32m   gpsim source cached\033[0m"
fi
build_gpsim_variant "$GLIB_DIR/target" 0 "$STAMP_DIR/gpsim_st.key" "$STAMP_DIR/glib_st.key"
build_gpsim_variant "$GLIB_DIR/target_mt" 1 "$STAMP_DIR/gpsim_mt.key" "$STAMP_DIR/glib_mt.key"
echo -e "\033[1;32m ---------------------- build picsimlab ---------------------- \033[0m"
PICSIMLAB_SOURCE_KEY="$(source_tree_hash)"
PICSIMLAB_DEPS_KEY="$(deps_cache_hash)"
PICSIMLAB_KEY="picsimlab|$CACHE_ENV_KEY|${PICSIMLAB_SOURCE_KEY}|${PICSIMLAB_DEPS_KEY}"
if cache_matches "$STAMP_DIR/picsimlab.key" "$PICSIMLAB_KEY" \
	"$ROOT_DIR/src/wasm/html/picsimlab_mt.html" \
	"$ROOT_DIR/src/wasm/html/picsimlab_mt.js" \
	"$ROOT_DIR/src/wasm/html/picsimlab_mt.wasm" \
	"$ROOT_DIR/src/wasm/html/picsimlab_wasm.html" \
	"$ROOT_DIR/src/wasm/html/picsimlab_wasm.js" \
	"$ROOT_DIR/src/wasm/html/picsimlab_wasm.wasm" \
	"$ROOT_DIR/src/wasm/html/picsimlab.data"; then
	echo -e "\033[1;32m   picsimlab cached\033[0m"
else
	(
		cd "$ROOT_DIR/src"
		cl make clean
		cl make -f Makefile.WASM_MT -j"$(nproc)"
		cl make clean
		cl make -f Makefile.WASM -j"$(nproc)"
	)
	save_cache_key "$STAMP_DIR/picsimlab.key" "$PICSIMLAB_KEY"
fi

emrun "$ROOT_DIR/src/wasm/html/picsimlab_mt.html"
