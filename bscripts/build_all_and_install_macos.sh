#!/usr/bin/env bash
#show errors in color red 
set -euo pipefail
cl()("$@" 2>&1>&3|sed $'s,.*,\e[31m&\e[m,'>&2)3>&1

# We do not support installation into system directories on macOS
if [ -z "${DESTDIR-}" ]; then
    echo "Error: DESTDIR environment variable is not set." >&2
    echo "Building and installing the project on macOS without the DESTDIR variable set is not possible." >&2
    exit 1
fi
mkdir -p ${DESTDIR/#\~/$HOME}
DESTDIR="$(realpath "${DESTDIR/#\~/$HOME}")"

# Check if Command Line Tools are installed
if ! xcode-select -p &> /dev/null; then
    echo "Command Line Developer Tools are not installed."
    echo "Please run 'xcode-select --install' to install them."
    exit 1
else
    echo "Command Line Developer Tools found at: $(xcode-select -p)"
fi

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

if [ "$(uname -m)" = "x86_64" ]; then
    # Keep the x86_64 Homebrew prefix ahead of the arm64 runner Homebrew.
    export PATH="/usr/local/bin:/usr/local/sbin:$HOME/.local/bin:/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:/opt/homebrew/sbin"
fi

echo -e "\033[1;32m ---------------------- installing deps from homebrew ---------------------\033[0m"
brew install -y --overwrite pkg-config wxwidgets openal-soft cmake libelf gpsim libgcrypt libslirp minizip
echo -e "\033[1;32m ---------------------- installing python using uv--- ---------------------\033[0m"
mkdir -p "$HOME/.local/bin"
if [ "$(uname -m)" = "x86_64" ]; then
    # The uv install script detects the physical ARM hardware under Rosetta
    # and would download the aarch64 uv/Python. Install the x86_64 uv binary
    # explicitly so QEMU's Python/Meson environment is also x86_64.
    curl -LsSf https://github.com/astral-sh/uv/releases/download/0.14.0/uv-x86_64-apple-darwin.tar.gz \
        | tar -xz -C "$HOME/.local"
    ln -sf "$HOME/.local/uv-x86_64-apple-darwin/uv" "$HOME/.local/bin/uv"
    ln -sf "$HOME/.local/uv-x86_64-apple-darwin/uvx" "$HOME/.local/bin/uvx"
    export PATH="$HOME/.local/bin:$PATH"
else
    brew install -y uv
fi
# Python 3.11 is used as it works on both macOS 15 and macOS 26.
uv python install 3.11
PYTHON_BIN="$(uv python find 3.11)"
ln -sf "$PYTHON_BIN" "$HOME/.local/bin/python3"
ln -sf "$PYTHON_BIN" "$HOME/.local/bin/python"
export PATH="$HOME/.local/bin:$(brew --prefix)/bin:$(brew --prefix)/sbin:$PATH"
echo "Python path: $(command -v python3)"
echo "Python version: $(python3 --version)"
echo -e "\033[1;32m ---------------------- configuring the build environment -----------------\033[0m"
# Due to some macOS conflicts openal is not discovered automatically
HOMEBREW_PREFIX="$(brew --prefix)"
OPENAL_PREFIX="$(brew --prefix openal-soft)"
LIBELF_PREFIX="$(brew --prefix libelf)"
MINIZIP_PREFIX="$(brew --prefix minizip)"
export HOMEBREW_PREFIX
if [ "$(uname -m)" = "x86_64" ]; then
    unset PKG_CONFIG_LIBDIR
    export PKG_CONFIG_PATH="${HOMEBREW_PREFIX}/lib/pkgconfig:${HOMEBREW_PREFIX}/share/pkgconfig:${OPENAL_PREFIX}/lib/pkgconfig:${LIBELF_PREFIX}/lib/pkgconfig"
else
    export PKG_CONFIG_PATH="${HOMEBREW_PREFIX}/lib/pkgconfig:${HOMEBREW_PREFIX}/share/pkgconfig:${OPENAL_PREFIX}/lib/pkgconfig:${LIBELF_PREFIX}/lib/pkgconfig:${PKG_CONFIG_PATH-}"
fi
export CPPFLAGS="-I${OPENAL_PREFIX}/include -I${LIBELF_PREFIX}/include -I${MINIZIP_PREFIX}/include ${CPPFLAGS-}"
export LDFLAGS="-L${OPENAL_PREFIX}/lib -L${LIBELF_PREFIX}/lib -L${MINIZIP_PREFIX}/lib ${LDFLAGS-}"
export CMAKE_PREFIX_PATH="${OPENAL_PREFIX}${CMAKE_PREFIX_PATH:+:${CMAKE_PREFIX_PATH}}"
rm -rf build_all
cl mkdir -p build_all
cd build_all
echo -e "\033[1;32m ---------------------- download deps -------------------------------------\033[0m"
git clone --depth=1 https://github.com/lcgamboa/picsim.git
git clone --depth=1 https://github.com/lcgamboa/lxrad.git
git clone --depth=1 https://github.com/lcgamboa/lxrad_nogui.git
git clone --depth=1 https://github.com/lcgamboa/simavr.git
git clone --depth=1 https://github.com/lcgamboa/uCsim_picsimlab.git
git clone --depth=1 --no-single-branch https://github.com/lcgamboa/qemu.git
echo -e "\033[1;32m ---------------------- build and install picsim ------------------------- \033[0m"
cd picsim
cl git pull --no-rebase
cl make clean
cl make -j$(getconf _NPROCESSORS_ONLN)
cl make install
cd ..
echo -e "\033[1;32m ---------------------- build and install lxrad -------------------------- \033[0m"
cd lxrad
git pull --no-rebase
cl ./make_deps.sh
cl ./configure --prefix=${DESTDIR}
cl make clean
cl make -j$(getconf _NPROCESSORS_ONLN)
cl make install
cd ..
echo -e "\033[1;32m ---------------------- build lxrad nogui --------------------------------- \033[0m"
cd lxrad_nogui
cl make clean
LX_RAD_NOGUI_CFLAGS="-O2 -ggdb -Wall -D_LX_NOGUI -D_REENTRANT -D_USE_MATH_DEFINES -std=c++17 -I${OPENAL_PREFIX}/include -I${MINIZIP_PREFIX}/include -I${HOMEBREW_PREFIX}/include"
cl make static -j$(getconf _NPROCESSORS_ONLN) CC=c++ \
    CFLAGS="${LX_RAD_NOGUI_CFLAGS}" ARCFLAGS="${LX_RAD_NOGUI_CFLAGS}"
cd ..
echo -e "\033[1;32m ---------------------- build and install simavr ------------------------- \033[0m"
cd simavr
git pull --no-rebase
# simavr's Makefile requires an avr-gcc Cellar directory on macOS even for
# build-simavr, but avr-gcc is only used by its examples/tests targets.
if [ "$(uname)" = "Darwin" ]; then
    mkdir -p "$(brew --prefix)/Cellar/avr-gcc-not-installed"
fi
cl make clean
cl make build-simavr -j$(getconf _NPROCESSORS_ONLN)
cl make install-simavr
cd ../
echo -e "\033[1;32m ---------------------- build and install uCsim -------------------------- \033[0m"
cd uCsim_picsimlab
git pull --no-rebase
cl ./config_linux.sh
cl make clean
cl make -j$(getconf _NPROCESSORS_ONLN)
cd picsimlab
cl make clean
cl make -j$(getconf _NPROCESSORS_ONLN)
cl make install
cd ../../
echo -e "\033[1;32m ---------------------- build qemu  ---------------------- \033[0m"
cd qemu
cl git checkout -f picsimlab-stm32
git pull --no-rebase
cl ./build_libqemu-stm32.sh
cd build
cl install -d ../../../lib/qemu/
cl cp libqemu-stm32.dylib ../../../lib/qemu/
cd ..
cl git checkout -f picsimlab-esp32
cl ./build_libqemu-esp32.sh
cd build
cl cp libqemu-xtensa.dylib ../../../lib/qemu/
cl cp libqemu-riscv32.dylib ../../../lib/qemu/
cd ..
cl install -d ../../lib/qemu/fw
cl cp pc-bios/esp32-v3-rom*.bin pc-bios/esp32c3-rom.bin ../../lib/qemu/fw/
cd ..
echo -e "\033[1;32m ---------------------- build and install picsimlab ---------------------- \033[0m"
cd ../
cl make clean
cl make -j$(getconf _NPROCESSORS_ONLN)
cl make install
echo -e "\033[1;32m ---------------------- build and install picsimlab nogui ---------------- \033[0m"
cl make -C src -f Makefile.NOGUI clean
cl make -C src LIBPATH="../build_all/" PREFIX="${DESTDIR}" -j$(getconf _NPROCESSORS_ONLN) -f Makefile.NOGUI
cl make -C src LIBPATH="../build_all/" PREFIX="${DESTDIR}" -f Makefile.NOGUI install
echo -e "\033[1;32mPICSimLab has been built and installed successfully\033[0m"
echo -e "\033[1;32mYou can run it using \033[1;34m$DESTDIR/bin/picsimlab\033[1;32m command \033[0m"
echo -e "\033[1;32mThe NOGUI version is available at \033[1;34m$DESTDIR/bin/picsimlab_NOGUI\033[1;32m\033[0m"
