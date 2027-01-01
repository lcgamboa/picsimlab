#!/usr/bin/env zsh
#show errors in color red
set -euo pipefail

. ./VERSION

VERSION_="${VERSION}_${DATE}"

# We do not support installation into system directories on macOS
if [ -z "${DESTDIR-}" ]; then
    echo "Error: DESTDIR environment variable is not set." >&2
    echo "You should set the same value as while calling build_all_and_install_macos.sh" >&2
    exit 1
fi
mkdir -p ${DESTDIR/#\~/$HOME}
DESTDIR="$(realpath "${DESTDIR/#\~/$HOME}")"

# Check for Homebrew
if ! command -v brew &> /dev/null; then
    echo "--------------------------------------------------------"
    echo "Homebrew is required but not installed."
    echo "Please install it from the official website: https://brew.sh"
    echo 'ATTENTION! Follow the "Next Steps" instructions to update your .zprofile?'
    echo "--------------------------------------------------------"
    exit 1
fi
# Check if brew is actually accessible in the path
# (Sometimes 'brew' is installed but the paths are not set up)
if [[ ":$PATH:" != *":$(brew --prefix)/bin:"* ]]; then
    echo "--------------------------------------------------------"
    echo "Homebrew is installed, but it is not in your PATH."
    echo 'Please ensure you have run the "Next steps" instructions from the Homebrew installer'
    echo "--------------------------------------------------------"
    exit 1
fi
echo "Homebrew is installed correctly. Proceeding..."
HOMEBREW_PREFIX=$(brew --prefix)

# ImageMagick has no x86_64 bottle for macOS 26; avoid building it from source.
if [ "$(uname -m)" = "x86_64" ]; then
    brew install -y create-dmg
else
    brew install -y imagemagick create-dmg
fi

# The path to this script
SCRIPTDIR=$(cd -- "$(dirname -- "$0")" && pwd)

# Create an app bundle template
cd ${SCRIPTDIR}/../macos
rm -rf PICSimLab.app
mkdir PICSimLab.app
mkdir PICSimLab.app/Contents
mkdir PICSimLab.app/Contents/MacOS
mkdir PICSimLab.app/Contents/lib
mkdir PICSimLab.app/Contents/Resources

# Substitute the correct version into Info.plist
source ../VERSION
export MACOSX_BUNDLE_SHORT_VERSION_STRING="$VERSION"
export MACOSX_BUNDLE_BUNDLE_VERSION="$VERSION"
envsubst < Info.plist.in > PICSimLab.app/Contents/Info.plist

cd PICSimLab.app/Contents/

# Copy executables, libraries and shared files
cp -P ${DESTDIR}/bin/* MacOS
if [[ ! -f "${DESTDIR}/bin/picsimlab_NOGUI" ]]; then
    echo "Error: ${DESTDIR}/bin/picsimlab_NOGUI was not found." >&2
    echo "Run build_all_and_install_macos.sh first." >&2
    exit 1
fi
cp -P "${DESTDIR}/bin/picsimlab_NOGUI" MacOS/picsimlab_NOGUI
cp -P ${DESTDIR}/lib/*.dylib* lib
cp -rP ${DESTDIR}/lib/picsimlab lib/
cp -rP ${DESTDIR}/share ./

# Fix library paths and IDs
typeset -a QUEUE
typeset -A QUEUED
typeset -A ORIGDIR
enqueue() {
    local p="$1"
    if [[ -e "$p" && -z "${QUEUED[$p]-}" ]]; then
        QUEUED[$p]=1
        QUEUE+=("$p")
        ORIGDIR[$p]=${p%/*}
    fi
}
for p in MacOS/*(N); do
    [[ -f "$p" ]] && enqueue "$p"
done
for p in lib/*.dylib*(N) lib/picsimlab/qemu/*.dylib(N); do
    [[ -f "$p" ]] && enqueue "$p"
done
typeset -i qi=1
while (( qi <= ${#QUEUE[@]} )); do
    exec_path=${QUEUE[$qi]}
    qi+=1
    exec_name=${exec_path##*/}
    exec_path_original=${ORIGDIR[$exec_path]}

    echo "Processing: $exec_path"
    typeset -a LIBS
    LIBS=( ${(f)"$(otool -L $exec_path | awk 'NR>1 {print $1}')"} )
    for lib_path in "${LIBS[@]}"; do
        if [[ "$lib_path" == "${HOMEBREW_PREFIX}"* ]]; then
            lib_resolved_path=${lib_path:A}
            lib_name=${lib_resolved_path##*/}
            lib_install_path="lib/$lib_name"
            if [[ ! -e "$lib_install_path" ]]; then
                cp "$lib_resolved_path" "$lib_install_path"
                enqueue "$lib_install_path"
                ORIGDIR[$lib_install_path]=${lib_resolved_path%/*}
            fi
            install_name_tool -change "$lib_path" "@rpath/$lib_name" "$exec_path"
        elif [[ "$lib_path" == @rpath/* ]]; then
            # At the moment we assume all the @rpath libs are in the same dir with the lib which references them
            lib_name=${lib_path##*/}
            lib_path_file=${exec_path_original}/${lib_name}
            lib_resolved_path=${lib_path_file:A}
            lib_name=${lib_resolved_path##*/}
            lib_install_path="lib/$lib_name"
            if [[ ! -e $lib_install_path ]]; then
                cp "$lib_resolved_path" "$lib_install_path"
                enqueue "$lib_install_path"
                ORIGDIR[$lib_install_path]=${lib_resolved_path%/*}
            fi
            install_name_tool -change "$lib_path" "@rpath/$lib_name" "$exec_path"
        fi
    done
    if [[ "$exec_path" == *.dylib ]]; then
        install_name_tool -id "@rpath/$exec_name" "$exec_path"
        for rpath in ${(f)"$(otool -l "$exec_path" | awk '/cmd LC_RPATH/{getline; getline; print $2}')"}; do
            install_name_tool -delete_rpath "$rpath" "$exec_path"
        done
    fi
done

# Sign every nested file first. The main executable/bundle is signed at
# the end, after all its subcomponents are validly signed.
for f in MacOS/*(N); do
    [[ "$f" == "MacOS/picsimlab" ]] && continue
    [[ -f "$f" ]] || continue
    codesign --force -s - "$f"
done
for f in lib/*(N) lib/**/*(N); do
    [[ -f "$f" ]] || continue
    if file "$f" | grep -q "Mach-O"; then
        codesign --force -s - "$f"
    fi
done

# Create an icns file for a given SVG (with a PNG fallback for older x86_64 macOS).
make_icns() {
    local svg_file="$1"
    local png_file="$2"
    local out_file="$3"

    rm -rf MyIcon.iconset
    mkdir MyIcon.iconset
    if [ "$(uname -m)" = "x86_64" ]; then
        # Render SVG with macOS Quick Look instead of ImageMagick; fall back to
        # the bundled PNG if Quick Look cannot generate a thumbnail.
        rm -rf ql_logo
        mkdir ql_logo
        if qlmanage -t -s 1024 -o ql_logo "$svg_file" >/dev/null 2>&1 && [ -f "ql_logo/${svg_file:t}.png" ]; then
            cp "ql_logo/${svg_file:t}.png" logo.png
        elif [ -f "$png_file" ]; then
            cp "$png_file" logo.png
        else
            echo "Error: icon source '$svg_file' not found." >&2
            exit 1
        fi
        rm -rf ql_logo
        sips -z 1024 1024 logo.png --out logo_resized.png >/dev/null
        mv logo_resized.png logo.png
    else
        if [ ! -f "$svg_file" ]; then
            echo "Error: icon source '$svg_file' not found." >&2
            exit 1
        fi
        if ! magick "$svg_file" logo.png; then
            if [ -f "$png_file" ]; then
                sips -z 1024 1024 "$png_file" --out logo.png >/dev/null
            else
                echo "Error: failed to render icon '$svg_file'." >&2
                exit 1
            fi
        fi
    fi
    sips -z 16 16     logo.png --out MyIcon.iconset/icon_16x16.png
    sips -z 32 32     logo.png --out MyIcon.iconset/icon_16x16@2x.png
    sips -z 32 32     logo.png --out MyIcon.iconset/icon_32x32.png
    sips -z 64 64     logo.png --out MyIcon.iconset/icon_32x32@2x.png
    sips -z 128 128   logo.png --out MyIcon.iconset/icon_128x128.png
    sips -z 256 256   logo.png --out MyIcon.iconset/icon_128x128@2x.png
    sips -z 256 256   logo.png --out MyIcon.iconset/icon_256x256.png
    sips -z 512 512   logo.png --out MyIcon.iconset/icon_256x256@2x.png
    sips -z 512 512   logo.png --out MyIcon.iconset/icon_512x512.png
    mv logo.png MyIcon.iconset/icon_512x512@2x.png
    iconutil -c icns MyIcon.iconset
    rm -R MyIcon.iconset
    mv MyIcon.icns "$out_file"
}

make_icns "${DESTDIR}/share/picsimlab/logo.svg" \
          "${DESTDIR}/share/picsimlab/picsimlab.png" \
          "Resources/AppIcon.icns"
make_icns "${DESTDIR}/share/picsimlab/picsimlab_NOGUI.svg" \
          "${DESTDIR}/share/picsimlab/picsimlab_NOGUI.png" \
          "Resources/picsimlab_NOGUI.icns"
make_icns "${DESTDIR}/share/picsimlab/picsimlab_tool.svg" \
          "${DESTDIR}/share/picsimlab/picsimlab_tool.png" \
          "Resources/picsimlab_tool.icns"

cd ../..
codesign --force --sign - "PICSimLab.app"

create-dmg \
  --volname "PICSimLab Installer" \
  --window-pos 200 120 \
  --window-size 600 400 \
  --icon-size 100 \
  --icon "PICSimLab.app" 175 120 \
  --hide-extension "PICSimLab.app" \
  --app-drop-link 425 120 \
  --overwrite \
  "PICSimLab.dmg" \
  "PICSimLab.app"

codesign --force --sign - "PICSimLab.dmg"

DESTDIR=release_${VERSION_}
mkdir ../${DESTDIR}
lversion=$(echo "macOS_$(sw_vers -productVersion)_$(uname -m)" | sed -e 's/ /_/g' | sed -e 's/\//_/g')
 
mv PICSimLab.dmg  ../${DESTDIR}/PICSimLab_${VERSION_}_${lversion}.dmg