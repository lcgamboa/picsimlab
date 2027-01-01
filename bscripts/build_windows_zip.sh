#!/bin/bash -x 

. VERSION

VERSION="${VERSION}_${DATE}"

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR/.."
DIR="$(pwd)"

ensure_windows_runtime_dlls() {
	local arch="$1"
	local runtime="$2"
	local base_dir="$3"
	local pkg_arch
	local mirror="${MSYS2_MIRROR:-https://mirror.msys2.org/mingw/mingw${arch}}"
	local cache_dir="$base_dir/build_all/cache/msys2"
	local zstd_prog
	local pkg
	local archive
	local dir
	local tmp

	if [ -f "$runtime/libminizip-1.dll" ] && [ -f "$runtime/libbz2-1.dll" ]; then
		return
	fi

	case "$arch" in
		64) pkg_arch=x86_64 ;;
		32) pkg_arch=i686 ;;
		*)
			echo "Unsupported Windows architecture: $arch" >&2
			exit 1
			;;
	esac

	if command -v unzstd >/dev/null 2>&1; then
		zstd_prog="unzstd"
	elif command -v zstd >/dev/null 2>&1; then
		zstd_prog="zstd -d"
	else
		echo "Required command not found: unzstd (install zstd)" >&2
		exit 1
	fi

	mkdir -p "$runtime" "$cache_dir"
	tmp="$(mktemp -d)"
	for pkg in \
		"mingw-w64-${pkg_arch}-bzip2-1.0.8-4-any.pkg.tar.zst" \
		"mingw-w64-${pkg_arch}-minizip-1.4-3-any.pkg.tar.zst"; do
		archive=""
		for dir in "$cache_dir" "$base_dir/build_all/w${arch}_msys2/cache/msys2"; do
			if [ -s "$dir/$pkg" ]; then
				archive="$dir/$pkg"
				break
			fi
		done
		if [ -z "$archive" ]; then
			archive="$cache_dir/$pkg"
			rm -f "$archive.part"
			echo "Downloading $pkg"
			if ! wget -q -O "$archive.part" "$mirror/$pkg"; then
				rm -f "$archive.part"
				echo "Failed to download $mirror/$pkg" >&2
				exit 1
			fi
			mv "$archive.part" "$archive"
		fi
		rm -rf "$tmp/extract"
		mkdir -p "$tmp/extract"
		tar --use-compress-program="$zstd_prog" --no-same-owner -xf "$archive" -C "$tmp/extract"
		cp -f "$tmp/extract/mingw${arch}"/bin/*.dll "$runtime/"
	done
	rm -rf "$tmp"
}


if [ "$#" -ne 0 ]; then
BUILD_EXPERIMENTAL=1
fi

if [[ -z "$BUILD_EXPERIMENTAL" ]]; then
  TARGET=all
else
  TARGET=exp
fi

#compila windows 64 e 32 bits (normal e NOGUI)
make clean
make CXX="ccache x86_64-w64-mingw32-g++" FILE=Makefile.cross -j$(nproc) PKG=\"DEV\" ${TARGET}
make -C src -f Makefile.NOGUI_cross clean
make -C src CXX="ccache x86_64-w64-mingw32-g++" -f Makefile.NOGUI_cross -j$(nproc) PKG=\"DEV\" ${TARGET}
make clean
make CXX="ccache i686-w64-mingw32-g++" FILE=Makefile.cross_32 -j$(nproc) PKG=\"DEV\" ${TARGET}
make -C src -f Makefile.NOGUI_cross_32 clean
make -C src CXX="ccache i686-w64-mingw32-g++" -f Makefile.NOGUI_cross_32 -j$(nproc) PKG=\"DEV\" ${TARGET}
make clean

ensure_windows_runtime_dlls 64 "${DIR}/picsimlab_win64" "$DIR"
ensure_windows_runtime_dlls 32 "${DIR}/picsimlab_win32" "$DIR"

rm -Rf ${DIR}/picsimlab_win32/share/ 
rm -Rf ${DIR}/picsimlab_win64/share/ 

ARCHIVE_DIR="/tmp/picsimlab_archive"
rm -Rf "${ARCHIVE_DIR}" /tmp/picsimlab.tar
mkdir -p "${ARCHIVE_DIR}"
git archive --format=tar HEAD > /tmp/picsimlab.tar
tar xf /tmp/picsimlab.tar -C "${ARCHIVE_DIR}"
cp -Rv ${ARCHIVE_DIR}/share/ ${DIR}/picsimlab_win32/
cp -Rv ${ARCHIVE_DIR}/docs/  ${DIR}/picsimlab_win32/share/
cp -Rv ${ARCHIVE_DIR}/share/ ${DIR}/picsimlab_win64/
cp -Rv ${ARCHIVE_DIR}/docs/  ${DIR}/picsimlab_win64/share/
cp ${ARCHIVE_DIR}/COPYING ${ARCHIVE_DIR}/AUTHORS ${ARCHIVE_DIR}/THANKS ${ARCHIVE_DIR}/THIRD_PARTY_NOTICES.md ${DIR}/picsimlab_win32/
cp ${ARCHIVE_DIR}/COPYING ${ARCHIVE_DIR}/AUTHORS ${ARCHIVE_DIR}/THANKS ${ARCHIVE_DIR}/THIRD_PARTY_NOTICES.md ${DIR}/picsimlab_win64/

#cria instalacao windows
cd ${DIR}
rm -Rf picsimlab_win32/share/docs
rm -Rf picsimlab_win64/share/docs 

if [[ -n "$BUILD_EXPERIMENTAL" ]]; then
  zip -r PICSimLab_${VERSION}_win64_experimental.zip picsimlab_win64/ 
  zip -r PICSimLab_${VERSION}_win32_experimental.zip picsimlab_win32/ 
else
  zip -r PICSimLab_${VERSION}_win64.zip picsimlab_win64/ 
  zip -r PICSimLab_${VERSION}_win32.zip picsimlab_win32/ 
fi

mkdir release_${VERSION}
mv *.zip  release_${VERSION}
