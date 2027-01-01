#!/bin/bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR/.."

. VERSION
. "$SCRIPT_DIR/deps.lock"

APP_VERSION_NUM="${VERSION}"
VERSION="${VERSION}_${DATE}"

BUILD_EXPERIMENTAL=""
TARGET=all
if [ "$#" -ne 0 ]; then
	BUILD_EXPERIMENTAL=1
	TARGET=exp
fi

# show errors in color red
set -o pipefail
cl()("$@" 2>&1>&3 | sed $'s,.*,\e[31m&\e[m,'>&2)3>&1

log() {
	echo -e "\033[1;32m$*\033[0m"
}

MIRROR="${MSYS2_MIRROR:-https://mirror.msys2.org/mingw/mingw32}"
BASE_DIR="$(pwd)"
BUILD_DIR="$BASE_DIR/build_all/w32_msys2"
CACHE_DIR="$BUILD_DIR/cache"
MSYS2_ROOT="$BUILD_DIR/msys2_root"
DEV_DIR="$BASE_DIR/dev_w32"
RUNTIME_DIR="$BASE_DIR/picsimlab_win32"
PATCH_DIR="$BASE_DIR/bscripts/patches"

# Packages used from the MSYS2 MINGW64 repository.
# Versions are pinned to keep the build reproducible; update them from
# https://mirror.msys2.org/mingw/mingw32/ when needed.
MSYS2_PACKAGES=(
	mingw-w64-i686-brotli-1.2.1-1-any.pkg.tar.zst
	mingw-w64-i686-bzip2-1.0.8-4-any.pkg.tar.zst
	mingw-w64-i686-c-ares-1.34.9-1-any.pkg.tar.zst
	mingw-w64-i686-curl-winssl-8.8.0-1-any.pkg.tar.zst
	mingw-w64-i686-expat-2.11.0-1-any.pkg.tar.zst
	mingw-w64-i686-gettext-runtime-1.0-2-any.pkg.tar.zst
	mingw-w64-i686-giflib-6.1.3-1-any.pkg.tar.zst
	mingw-w64-i686-glib2-2.90.1-1-any.pkg.tar.zst
	mingw-w64-i686-jbigkit-2.1-6-any.pkg.tar.zst
	mingw-w64-i686-lerc-4.1.1-1-any.pkg.tar.zst
	mingw-w64-i686-libdeflate-1.26-1-any.pkg.tar.zst
	mingw-w64-i686-libffi-3.8.3-1-any.pkg.tar.zst
	mingw-w64-i686-libgcc-16.2.0-9-any.pkg.tar.zst
	mingw-w64-i686-libgcrypt-1.12.2-2-any.pkg.tar.zst
	mingw-w64-i686-libgpg-error-1.60-1-any.pkg.tar.zst
	mingw-w64-i686-libiconv-1.19.1-1-any.pkg.tar.zst
	mingw-w64-i686-libidn2-2.3.8-5-any.pkg.tar.zst
	mingw-w64-i686-libjpeg-turbo-3.2.1-1-any.pkg.tar.zst
	mingw-w64-i686-libmysofa-1.3.4-1-any.pkg.tar.zst
	mingw-w64-i686-libpng-1.6.59-2-any.pkg.tar.zst
	mingw-w64-i686-libpsl-0.23.3-1-any.pkg.tar.zst
	mingw-w64-i686-libslirp-4.9.1-1-any.pkg.tar.zst
	mingw-w64-i686-libssh2-wincng-1.11.1-2-any.pkg.tar.zst
	mingw-w64-i686-libstdc++-16.2.0-9-any.pkg.tar.zst
	mingw-w64-i686-libtiff-4.7.2-2-any.pkg.tar.zst
	mingw-w64-i686-libunistring-1.5-1-any.pkg.tar.zst
	mingw-w64-i686-libwebp-1.6.0-1-any.pkg.tar.zst
	mingw-w64-i686-libwinpthread-14.0.0.r861.g1ab7bf398-1-any.pkg.tar.zst
	mingw-w64-i686-minizip-1.4-3-any.pkg.tar.zst
	mingw-w64-i686-openal-1.25.2-1-any.pkg.tar.zst
	mingw-w64-i686-pcre2-10.50-2-any.pkg.tar.zst
	mingw-w64-i686-pixman-0.46.4-3-any.pkg.tar.zst
	mingw-w64-i686-tzdata-2026f-1-any.pkg.tar.zst
	mingw-w64-i686-winpthreads-14.0.0.r861.g1ab7bf398-1-any.pkg.tar.zst
	mingw-w64-i686-wxwidgets3.2-common-3.2.6-2-any.pkg.tar.zst
	mingw-w64-i686-wxwidgets3.2-common-libs-3.2.6-2-any.pkg.tar.zst
	mingw-w64-i686-wxwidgets3.2-msw-3.2.6-2-any.pkg.tar.zst
	mingw-w64-i686-wxwidgets3.2-msw-libs-3.2.6-2-any.pkg.tar.zst
	mingw-w64-i686-xz-5.8.5-1-any.pkg.tar.zst
	mingw-w64-i686-zlib-1.4-4-any.pkg.tar.zst
	mingw-w64-i686-zstd-1.6.0-1-any.pkg.tar.zst
)

for cmd in wget tar unzip zip cmake git patch perl python3 sha256sum bzip2 ninja \
		i686-w64-mingw32-g++ i686-w64-mingw32-gcc \
		i686-w64-mingw32-g++-posix i686-w64-mingw32-gcc-posix \
		i686-w64-mingw32-objdump; do
	if ! command -v "$cmd" >/dev/null 2>&1; then
		echo "Required command not found: $cmd" >&2
		exit 1
	fi
done

if command -v unzstd >/dev/null 2>&1; then
	ZSTD_PROG="unzstd"
elif command -v zstd >/dev/null 2>&1; then
	ZSTD_PROG="zstd -d"
else
	echo "Required command not found: unzstd (install zstd)" >&2
	exit 1
fi

download() {
	local url="$1"
	local dest="$2"
	if [ ! -s "$dest" ]; then
		mkdir -p "$(dirname "$dest")"
		rm -f "$dest.part"
		log "Downloading $(basename "$dest")"
		cl wget -q -O "$dest.part" "$url"
		mv "$dest.part" "$dest"
	fi
}

prepare_git_source() {
	local url="$1"
	local dir="$2"
	local ref="${3:?pinned ref required}"
	if [ ! -d "$dir/.git" ]; then
		mkdir -p "$dir"
		git -C "$dir" init -q
		git -C "$dir" remote add origin "$url"
	fi
	git -C "$dir" remote set-url origin "$url"
	cl git -C "$dir" fetch --depth 1 origin "$ref"
	cl git -C "$dir" checkout -f -q FETCH_HEAD
	git -C "$dir" clean -fdxq
}

mkdir -p "$BUILD_DIR" "$CACHE_DIR/msys2" "$BUILD_DIR/bin"

log "-------------------------- MSYS2 packages --------------------------"
rm -rf "$MSYS2_ROOT"
mkdir -p "$MSYS2_ROOT"
for pkg in "${MSYS2_PACKAGES[@]}"; do
	download "$MIRROR/$pkg" "$CACHE_DIR/msys2/$pkg"
	cl tar --use-compress-program="$ZSTD_PROG" --no-same-owner \
		-xf "$CACHE_DIR/msys2/$pkg" -C "$MSYS2_ROOT"
done

log "------------------------- prepare dev_w32 --------------------------"
rm -rf "$DEV_DIR"
mkdir -p "$DEV_DIR/include" "$DEV_DIR/lib"

cp -a "$MSYS2_ROOT/mingw32/include/." "$DEV_DIR/include/"
cp -a "$MSYS2_ROOT"/mingw32/lib/*.dll.a "$DEV_DIR/lib/"
cp -a "$MSYS2_ROOT/mingw32/lib/glib-2.0" "$DEV_DIR/lib/"
cp -a "$MSYS2_ROOT/mingw32/lib/wx" "$DEV_DIR/lib/"

# Paths/names expected by the existing Makefile.cross.
ln -sfn msw-unicode-3.2 "$DEV_DIR/lib/wx/include/i686-w64-mingw32-msw-unicode-3.2"
ln -sfn libwx_mswu_core-3.2.dll.a "$DEV_DIR/lib/libwx_mswu_core-3.2-i686-w64-mingw32.dll.a"
ln -sfn libwx_baseu-3.2.dll.a "$DEV_DIR/lib/libwx_baseu-3.2-i686-w64-mingw32.dll.a"
ln -sfn libopenal.dll.a "$DEV_DIR/lib/libOpenAL32.dll.a"

# pkg-config wrapper used by gpsim and qemu.
PKGCONFIG_WRAP="$BUILD_DIR/bin/i686-w64-mingw32-pkg-config"
cat > "$PKGCONFIG_WRAP" <<EOF
#!/bin/bash
export PKG_CONFIG_LIBDIR="$MSYS2_ROOT/mingw32/lib/pkgconfig"
export PKG_CONFIG_SYSROOT_DIR="$MSYS2_ROOT"
exec pkg-config "\$@"
EOF
chmod +x "$PKGCONFIG_WRAP"

# Use the POSIX-thread MinGW toolchain to match MSYS2's C/C++ runtime ABI.
# Link the C++ runtime (libstdc++/libgcc) statically: Ubuntu 24.04's GCC 13
# headers reference _ZSt21ios_base_library_initv, which is missing from the
# MSYS2 GCC 16 libstdc++-6.dll shipped in the runtime. MSYS2 DLLs (wxWidgets,
# etc.) still use the shipped dynamic libstdc++/libgcc DLLs.
POSIX_CXX="$(command -v i686-w64-mingw32-g++-posix)"
POSIX_CC="$(command -v i686-w64-mingw32-gcc-posix)"
cat > "$BUILD_DIR/bin/i686-w64-mingw32-g++" <<EOF
#!/bin/bash
exec "$POSIX_CXX" -L"$MSYS2_ROOT/mingw32/lib" "\$@" -static-libgcc -static-libstdc++
EOF
cat > "$BUILD_DIR/bin/i686-w64-mingw32-gcc" <<EOF
#!/bin/bash
exec "$POSIX_CC" -L"$MSYS2_ROOT/mingw32/lib" "\$@"
EOF
chmod +x "$BUILD_DIR/bin/i686-w64-mingw32-g++" "$BUILD_DIR/bin/i686-w64-mingw32-gcc"

export PATH="$BUILD_DIR/bin:$PATH"
export PKG_CONFIG_LIBDIR="$MSYS2_ROOT/mingw32/lib/pkgconfig"
export PKG_CONFIG_SYSROOT_DIR="$MSYS2_ROOT"

log "------------------------- prepare runtime --------------------------"
rm -rf "$RUNTIME_DIR"
mkdir -p "$RUNTIME_DIR"
cp -a "$BASE_DIR/share" "$RUNTIME_DIR/"
cp "$BASE_DIR/AUTHORS" "$BASE_DIR/COPYING" "$BASE_DIR/THANKS" "$BASE_DIR/THIRD_PARTY_NOTICES.md" "$RUNTIME_DIR/"

log "------------------- build lxrad against MSYS2 wx -------------------"
# The wxWidgets package from MSYS2 is built with wxUSE_STL=1, so lxrad
# must be built with the same wxWidgets configuration.
LX_SRC="$BUILD_DIR/lxrad"
LUNA_SRC="$BUILD_DIR/lunasvg"
prepare_git_source "$LX_RAD_REPO" "$LX_SRC" "$LX_RAD_REF"
prepare_git_source "$LUNASVG_REPO" "$LUNA_SRC" "$LUNASVG_REF"

cl cmake -S "$LUNA_SRC" -B "$LUNA_SRC/buildw32" \
	-DCMAKE_SYSTEM_NAME=Windows \
	-DCMAKE_C_COMPILER=i686-w64-mingw32-gcc \
	-DCMAKE_CXX_COMPILER=i686-w64-mingw32-g++ \
	-DCMAKE_RC_COMPILER=i686-w64-mingw32-windres \
	-DCMAKE_BUILD_TYPE=Release \
	-DBUILD_SHARED_LIBS=OFF \
	-DBUILD_STATIC_LIBS=ON
cl cmake --build "$LUNA_SRC/buildw32" --parallel "$(nproc)"

WX_VERSION=$(awk '
	/^#define wxMAJOR_VERSION/ {a=$3}
	/^#define wxMINOR_VERSION/ {b=$3}
	/^#define wxRELEASE_NUMBER/ {c=$3}
	END {print a "." b "." c}
' "$DEV_DIR/include/wx-3.2/wx/version.h")

WXCONFIG="$BUILD_DIR/bin/i686-w64-mingw32-msw-unicode-3.2"
cat > "$WXCONFIG" <<EOF
#!/bin/bash
SYS="$DEV_DIR"
case "\$1" in
	--version) echo "$WX_VERSION" ;;
	--cflags|--cxxflags)
		echo "-I\$SYS/include/wx-3.2 -I\$SYS/lib/wx/include/msw-unicode-3.2 -D_FILE_OFFSET_BITS=64 -DWXUSINGDLL -D__WXMSW__ -mthreads"
		;;
	--libs)
		echo "-L\$SYS/lib -lwx_mswu_core-3.2 -lwx_baseu-3.2 -mthreads"
		;;
	*) echo "" ;;
esac
EOF
chmod +x "$WXCONFIG"

(
	cd "$LX_SRC"
	export CC=i686-w64-mingw32-gcc
	export CXX=i686-w64-mingw32-g++
	export RANLIB=i686-w64-mingw32-ranlib
	export DLLTOOL=i686-w64-mingw32-dlltool
	export LD=i686-w64-mingw32-ld
	export NM=i686-w64-mingw32-nm
	export OPENAL_CFLAGS="-I$DEV_DIR/include"
	export OPENAL_LIBS="-L$DEV_DIR/lib -lopenal"

	cl ./configure --host=i686-w64-mingw32 \
		--with-mingw \
		--with-wx-config=i686-w64-mingw32-msw-unicode-3.2 \
		--prefix="$DEV_DIR" \
		CFLAGS="-D_USE_MATH_DEFINES -DLUNASVG_BUILD_STATIC"
	cp lib/Makefile.cross_32 lib/Makefile
	cl make -C lib -j"$(nproc)"
)

cp "$LX_SRC/lib/lxrad.dll.a" "$DEV_DIR/lib/lxrad.dll.a"
mkdir -p "$DEV_DIR/include/lxrad"
cp "$LX_SRC"/include/*.h "$DEV_DIR/include/lxrad/"
cp "$LX_SRC/lib/lxrad.dll" "$RUNTIME_DIR/lxrad.dll"

log "------------------- build lxrad_nogui against MSYS2 libs --------------"
LXNOGUI_SRC="$BUILD_DIR/lxrad_nogui"
prepare_git_source "$LX_RAD_NOGUI_REPO" "$LXNOGUI_SRC" "$LX_RAD_NOGUI_REF"
(
	cd "$LXNOGUI_SRC"
	LXNOGUI_CFLAGS="-O2 -Wall -D_LX_NOGUI -D_REENTRANT -D_WIN_ -D_USE_MATH_DEFINES -std=c++17 -I$DEV_DIR/include -I$LXNOGUI_SRC/include -I$LXNOGUI_SRC"
	cl make -C lib static -j"$(nproc)" \
		CC="$POSIX_CXX" \
		CFLAGS="$LXNOGUI_CFLAGS" ARCFLAGS="$LXNOGUI_CFLAGS" \
		AR=i686-w64-mingw32-ar
)

mkdir -p "$DEV_DIR/include/lxrad_nogui"
cp "$LXNOGUI_SRC"/include/*.h "$DEV_DIR/include/lxrad_nogui/"
cp "$LXNOGUI_SRC/lib/liblxrad_NOGUI.a" "$DEV_DIR/lib/"

log "----------------------------- build picsim -------------------------"
PICSIM_SRC="$BUILD_DIR/picsim"
prepare_git_source "$PICSIM_REPO" "$PICSIM_SRC" "$PICSIM_REF"
cl make -C "$PICSIM_SRC/src" -f Makefile.cross_32 -j"$(nproc)"

mkdir -p "$DEV_DIR/include/picsim"
cp "$PICSIM_SRC"/include/*.h "$DEV_DIR/include/picsim/"
cp "$PICSIM_SRC/src/picsim.dll.a" "$DEV_DIR/lib/"
cp "$PICSIM_SRC/src/picsim.dll" "$RUNTIME_DIR/"

log "----------------------------- build simavr -------------------------"
SIMAVR_SRC="$BUILD_DIR/simavr"
prepare_git_source "$SIMAVR_REPO" "$SIMAVR_SRC" "$SIMAVR_REF"
(
	cd "$SIMAVR_SRC"
	export CC=i686-w64-mingw32-gcc
	export AR=i686-w64-mingw32-ar
	export RANLIB=i686-w64-mingw32-ranlib
	export CFLAGS="${CFLAGS-} -D_NO_ELF"
	cl make -C simavr config
	cl make -C simavr -j"$(nproc)" obj-i686-w64-mingw32/libsimavr.a
	cl i686-w64-mingw32-gcc -shared \
		-Wl,--out-implib,simavr/obj-i686-w64-mingw32/simavr.dll.a \
		-Wl,--no-undefined -Wl,--enable-runtime-pseudo-reloc \
		-o simavr/obj-i686-w64-mingw32/simavr.dll \
		-Wl,--whole-archive simavr/obj-i686-w64-mingw32/libsimavr.a \
		-Wl,--no-whole-archive -lws2_32
)

mkdir -p "$DEV_DIR/include/simavr/avr" "$DEV_DIR/include/simavr/parts"
cp "$SIMAVR_SRC"/simavr/sim/*.h "$DEV_DIR/include/simavr/"
cp "$SIMAVR_SRC"/simavr/sim_core_*.h "$DEV_DIR/include/simavr/"
cp "$SIMAVR_SRC"/simavr/sim/avr/*.h "$DEV_DIR/include/simavr/avr/"
cp "$SIMAVR_SRC"/examples/parts/*.h "$DEV_DIR/include/simavr/parts/"
cp "$SIMAVR_SRC/simavr/obj-i686-w64-mingw32/simavr.dll.a" "$DEV_DIR/lib/"
cp "$SIMAVR_SRC/simavr/obj-i686-w64-mingw32/simavr.dll" "$RUNTIME_DIR/"

log "----------------------------- build gpsim --------------------------"
GPSIM_SRC="$BUILD_DIR/gpsim"
GPSIM_TAR="$CACHE_DIR/${GPSIM_TAR}"
download "https://sourceforge.net/projects/gpsim/files/gpsim/0.32.0/gpsim-0.32.1.tar.gz/download" "$GPSIM_TAR"
echo "${GPSIM_SHA256} $GPSIM_TAR" | sha256sum -c - >/dev/null
rm -rf "$GPSIM_SRC"
mkdir -p "$GPSIM_SRC"
cl tar -xzf "$GPSIM_TAR" -C "$GPSIM_SRC" --strip-components=1
(
	cd "$GPSIM_SRC"
	cl patch -p1 < "$PATCH_DIR/gpsim-0.32.1-win.patch"
	sed -i 's/as_fn_error \$? "popt not installed: cannot find popt.h" "\$LINENO" 5/:/' configure
	sed -i 's/as_fn_error \$? "Cannot find readline library" "\$LINENO" 5/:/' configure

	export CC=i686-w64-mingw32-gcc
	export CXX=i686-w64-mingw32-g++
	export RANLIB=i686-w64-mingw32-ranlib
	export DLLTOOL=i686-w64-mingw32-dlltool
	export LD=i686-w64-mingw32-ld
	export NM=i686-w64-mingw32-nm
	export AR=i686-w64-mingw32-ar
	export STRIP=i686-w64-mingw32-strip

	cl ./configure --host=i686-w64-mingw32 --disable-gui \
		--prefix="$BUILD_DIR/gpsim_install"
	cl make -C src -j"$(nproc)"
	cd src
	cl i686-w64-mingw32-g++ -shared \
		-Wl,--out-implib,libgpsim.dll.a -Wl,--no-undefined \
		-Wl,--enable-runtime-pseudo-reloc -o libgpsim.dll \
		.libs/*.o -L"$DEV_DIR/lib" -lglib-2.0 -lpthread \
		-static-libgcc -static-libstdc++ \
		-Wl,--exclude-libs,libgcc.a:libgcc_eh.a:libstdc++.a
)

mkdir -p "$DEV_DIR/include/gpsim"
cp "$GPSIM_SRC"/src/*.h "$DEV_DIR/include/gpsim/"
cp "$GPSIM_SRC/src/libgpsim.dll.a" "$DEV_DIR/lib/"
cp "$GPSIM_SRC/src/libgpsim.dll" "$RUNTIME_DIR/"

log "----------------------------- build ucsim --------------------------"
UCSIM_SRC="$BUILD_DIR/uCsim_picsimlab"
prepare_git_source "$UCSIM_REPO" "$UCSIM_SRC" "$UCSIM_REF"
(
	cd "$UCSIM_SRC"
	export CC=i686-w64-mingw32-gcc
	export CXX=i686-w64-mingw32-g++
	export RANLIB=i686-w64-mingw32-ranlib
	export DLLTOOL=i686-w64-mingw32-dlltool
	export LD=i686-w64-mingw32-ld
	export NM=i686-w64-mingw32-nm
	export AR=i686-w64-mingw32-ar
	export STRIP=i686-w64-mingw32-strip

	cl bash ./config_w32.sh
	cl make -j"$(nproc)"
	cl make -C picsimlab -f Makefile.cross_32 -j"$(nproc)"
)

mkdir -p "$DEV_DIR/include/ucsim"
cp "$UCSIM_SRC/picsimlab/ucsimlib.h" "$DEV_DIR/include/ucsim/"
cp "$UCSIM_SRC/picsimlab/ucsim.dll.a" "$DEV_DIR/lib/"
cp "$UCSIM_SRC/picsimlab/ucsim.dll" "$RUNTIME_DIR/"

log "------------------------------ build qemu --------------------------"
QEMU_SRC="$BUILD_DIR/qemu"
if [ ! -d "$QEMU_SRC/.git" ]; then
	mkdir -p "$QEMU_SRC"
	git -C "$QEMU_SRC" init -q
	git -C "$QEMU_SRC" remote add origin "$QEMU_REPO"
fi
git -C "$QEMU_SRC" remote set-url origin "$QEMU_REPO"

qemu_checkout() {
	local name="$1"
	local ref="${2:?pinned ref required}"
	cl git -C "$QEMU_SRC" fetch --depth 1 origin "$ref"
	cl git -C "$QEMU_SRC" checkout -f -q FETCH_HEAD
	git -C "$QEMU_SRC" clean -fdxq
	# QEMU's Meson wrap files point dtc/keycodemapdb to gitlab.com, which can
	# hang on some networks. Use the GitHub mirrors with the same revisions.
	for wrap in dtc keycodemapdb; do
		local f="$QEMU_SRC/subprojects/$wrap.wrap"
		if [ -f "$f" ]; then
			sed -i 's#https://gitlab.com/qemu-project/#https://github.com/qemu/#' "$f"
		fi
	done
}

# QEMU links slirp statically (dependency(..., static: true)). The MSYS2
# slirp.pc declares glib-2.0 as a public requirement, which makes meson also
# pick the static glib archive and duplicate symbols with QEMU's shared glib.
# QEMU links glib explicitly, so remove that transitive requirement.
slirp_pc="$MSYS2_ROOT/mingw32/lib/pkgconfig/slirp.pc"
sed -i '/^Requires: glib-2.0/d; /^Cflags.private:/d' "$slirp_pc"
# The MSYS2 static libslirp.a references CRT symbols (e.g. stat64) that are
# not provided by Ubuntu 24.04's MinGW CRT, and Meson older than 1.9 ignores
# Cflags.private. Link against libslirp's DLL import library instead; the
# runtime DLL dependency copy below includes libslirp-0.dll automatically.
cp -f "$MSYS2_ROOT/mingw32/lib/libslirp.dll.a" \
	"$MSYS2_ROOT/mingw32/lib/libslirp.a"

# MSYS2's i686 libslirp 4.9.1 header defines slirp_ssize_t as SSIZE_T (long),
# while QEMU 9.2 uses ssize_t (int). Both are 32-bit on i686; use ssize_t to
# match QEMU and avoid incompatible-pointer-type errors.
sed -i 's/typedef SSIZE_T slirp_ssize_t;/typedef ssize_t slirp_ssize_t;/' \
	"$MSYS2_ROOT/mingw32/include/slirp/libslirp.h"

qemu_configure_flags() {
	(cd "$QEMU_SRC" && ./configure --help | \
		perl -ne 'print if s/^  ([a-z][\w-]*) .*/\1/' | \
		tail -n +2 | awk '{print "--disable-"$1}' ORS=' ')
}

make_qemu_dll() {
	local base="$1"
	local lib="$2"
	local link_rsp="${base}.dll.rsp"
	rm -f "${base}.exe" "${base}.exe.rsp" "$link_rsp"
	cl ninja -d keeprsp
	if [ -f "${base}.exe.rsp" ]; then
		cp "${base}.exe.rsp" "$link_rsp"
	else
		# Older Meson (e.g. 1.5.0 used by QEMU on Ubuntu 24.04) does not
		# use response files for linking. Take the full link command from
		# ninja and convert it to a response file ourselves.
		local cmd
		cmd="$(ninja -t commands "${base}.exe" | tail -n 1)"
		if [[ "$cmd" == *"@${base}.exe.rsp"* ]]; then
			echo "Could not obtain QEMU link command for ${base}.exe" >&2
			exit 1
		fi
		printf '%s\n' "${cmd#* }" > "$link_rsp"
	fi
	sed -i "s/${base}\.exe\.p\/system_main\.c\.obj//g" "$link_rsp"
	sed -i "s/-o ${base}\.exe/-shared -o $lib/g" "$link_rsp"
	sed -i '$ s/$/ -Wl,--export-all-symbols/' "$link_rsp"
	cl i686-w64-mingw32-gcc -m32 -ggdb "@${link_rsp}" \
		-static-libgcc -static-libstdc++
}

qemu_checkout "stm32" "$QEMU_STM32_REF"
(
	cd "$QEMU_SRC"
	flags="$(qemu_configure_flags)"
	cl ./configure --target-list=arm-softmmu --extra-cflags=-fPIC --disable-slirp \
		$flags --enable-tcg --enable-system --disable-werror --disable-alsa \
		--enable-debug --enable-debug-info \
		--cross-prefix=i686-w64-mingw32- --disable-dsound
	cl make -j"$(nproc)"
	cd build
	make_qemu_dll "qemu-system-arm" "libqemu-stm32.dll"
	mkdir -p "$RUNTIME_DIR/lib/qemu/fw"
	cp libqemu-stm32.dll "$RUNTIME_DIR/lib/qemu/"
)

qemu_checkout "esp32" "$QEMU_ESP32_REF"
(
	cd "$QEMU_SRC"
	flags="$(qemu_configure_flags)"
	cl ./configure --target-list=xtensa-softmmu,riscv32-softmmu \
		--extra-cflags=-fPIC $flags --enable-tcg --enable-system \
		--disable-werror --disable-alsa --enable-debug --enable-debug-info \
		--enable-gcrypt --enable-slirp \
		--cross-prefix=i686-w64-mingw32- --disable-dsound
	cl make -j"$(nproc)"
	cd build
	make_qemu_dll "qemu-system-xtensa" "libqemu-xtensa.dll"
	make_qemu_dll "qemu-system-riscv32" "libqemu-riscv32.dll"
	mkdir -p "$RUNTIME_DIR/lib/qemu/fw"
	cp libqemu-xtensa.dll libqemu-riscv32.dll "$RUNTIME_DIR/lib/qemu/"
	cp "$QEMU_SRC"/pc-bios/esp32-v3-rom*.bin "$QEMU_SRC"/pc-bios/esp32c3-rom.bin \
		"$RUNTIME_DIR/lib/qemu/fw/"
)

log "---------------------------- build picsimlab -----------------------"
make clean
CXX_BUILD="i686-w64-mingw32-g++"
if command -v ccache >/dev/null 2>&1; then
	CXX_BUILD="ccache i686-w64-mingw32-g++"
fi
cl make CXX="$CXX_BUILD" FILE=Makefile.cross_32 -j"$(nproc)" PKG=\"DIST\" ${TARGET}

log "---------------------------- build picsimlab nogui -----------------"
cl make -C src -f Makefile.NOGUI_cross_32 clean
cl make -C src CXX="$CXX_BUILD" -f Makefile.NOGUI_cross_32 -j"$(nproc)" PKG=\"DIST\" ${TARGET}

log "---------------------- copy runtime libraries ----------------------"
# Copy the MSYS2 runtime DLL dependency closure into picsimlab_win32.
python3 - "$RUNTIME_DIR" "$MSYS2_ROOT/mingw32/bin" <<'PY'
import os
import re
import shutil
import subprocess
import sys

runtime, msysbin = sys.argv[1], sys.argv[2]

candidates = {}
for name in os.listdir(msysbin):
    if name.lower().endswith(".dll"):
        candidates[name.lower()] = os.path.join(msysbin, name)

def imported_dlls(path):
    try:
        out = subprocess.check_output(
            ["i686-w64-mingw32-objdump", "-p", path],
            text=True, stderr=subprocess.DEVNULL,
        )
    except Exception:
        return []
    return re.findall(r"DLL Name: (\S+)", out)

todo = []
for root, _dirs, files in os.walk(runtime):
    for name in files:
        if name.lower().endswith((".exe", ".dll")):
            todo.append(os.path.join(root, name))

seen = set()
processed = set()
missing = set()

while todo:
    path = todo.pop()
    if path in processed:
        continue
    processed.add(path)
    for dll in imported_dlls(path):
        key = dll.lower()
        if key in seen:
            continue
        seen.add(key)

        existing = os.path.join(runtime, dll)
        if os.path.isfile(existing):
            todo.append(existing)
            continue

        src = candidates.get(key)
        if src is not None:
            dst = os.path.join(runtime, os.path.basename(src))
            if not os.path.exists(dst):
                shutil.copy2(src, dst)
            todo.append(dst)
        elif key.startswith(("lib", "wx")):
            missing.add(dll)

if missing:
    print("Missing runtime DLLs: " + ", ".join(sorted(missing)), file=sys.stderr)
    sys.exit(1)
PY

rm -rf "$MSYS2_ROOT"

log "---------------------- create installer and zip --------------------"
sed -i -E "s/^#define MyAppVersion .*/#define MyAppVersion \"${VERSION}\"/; s/^#define MyAppVersionNumber .*/#define MyAppVersionNumber \"${APP_VERSION_NUM}\"/" package/picsimlab32.iss

# Refresh share/docs from git master, like build_dist.sh.
ARCHIVE_DIR="$BUILD_DIR/archive"
ARCHIVE_TAR="$BUILD_DIR/picsimlab.tar"
rm -rf "$ARCHIVE_DIR"
rm -f "$ARCHIVE_TAR"
git archive --format=tar HEAD > "$ARCHIVE_TAR"
mkdir -p "$ARCHIVE_DIR"
tar -xf "$ARCHIVE_TAR" -C "$ARCHIVE_DIR"
rm -rf "$RUNTIME_DIR/share"
cp -a "$ARCHIVE_DIR/share" "$RUNTIME_DIR/"
cp -a "$ARCHIVE_DIR/docs" "$RUNTIME_DIR/share/"
rm -rf "$RUNTIME_DIR/share/docs"
rm -f "$RUNTIME_DIR/picsimlab_w32.debug" "$RUNTIME_DIR/picsimlab_NOGUI_w32.debug"

ISCC="${ISCC:-/home/win/Program Files (x86)/Inno Setup 7/ISCC.exe}"
if [ ! -f "$ISCC" ]; then
	echo "Inno Setup ISCC not found: $ISCC" >&2
	exit 1
fi
if ! command -v wine >/dev/null 2>&1; then
	echo "wine not found (required to run Inno Setup ISCC)" >&2
	exit 1
fi
cl wine "$ISCC" package/picsimlab32.iss

if [ -n "$BUILD_EXPERIMENTAL" ]; then
	mv "picsimlab_${VERSION}_win32_setup.exe" "PICSimLab_${VERSION}_win32_experimental_setup.exe"
else
	mv "picsimlab_${VERSION}_win32_setup.exe" "PICSimLab_${VERSION}_win32_setup.exe"
	cp -v "$BASE_DIR/src/picsimlab_w32.debug" "$RUNTIME_DIR/"
	cp -v "$BASE_DIR/src/picsimlab_NOGUI_w32.debug" "$RUNTIME_DIR/"
	rm -f "PICSimLab_${VERSION}_w32-dev.zip"
	cl zip -qr "PICSimLab_${VERSION}_w32-dev.zip" picsimlab_win32/ dev_w32/
fi

mkdir -p "release_${VERSION}"
if [ -n "$BUILD_EXPERIMENTAL" ]; then
	mv "PICSimLab_${VERSION}_win32_experimental_setup.exe" "release_${VERSION}/"
else
	mv "PICSimLab_${VERSION}_win32_setup.exe" \
		"PICSimLab_${VERSION}_w32-dev.zip" "release_${VERSION}/"
fi

log "Done: $RUNTIME_DIR"
log "Release files: release_${VERSION}/"
