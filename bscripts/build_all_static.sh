#!/bin/bash
set -eo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR/.."
. "$SCRIPT_DIR/deps.lock"

cl()("$@" 2>&1>&3 | sed $'s,.*,\e[31m&\e[m,'>&2)3>&1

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

mkdir -p build_all
cd build_all
echo -e "\033[1;32m ---------------------- download deps -------------------------------------\033[0m"
prepare_git_source "$PICSIM_REPO" picsim "$PICSIM_REF"
prepare_git_source "$LX_RAD_REPO" lxrad "$LX_RAD_REF"
prepare_git_source "$LX_RAD_NOGUI_REPO" lxrad_nogui "$LX_RAD_NOGUI_REF"
prepare_git_source "$SIMAVR_REPO" simavr "$SIMAVR_REF"
prepare_git_source "$UCSIM_REPO" uCsim_picsimlab "$UCSIM_REF"
echo -e "\033[1;32m ---------------------- build picsim ------------------------- \033[0m"
cd picsim
cl make clean; make -j$(nproc)
cl ln -sfn ../include/ include/picsim
cd ..
echo -e "\033[1;32m ---------------------- build lxrad -------------------------- \033[0m"
cd lxrad
cl ./make_deps.sh
cl ./configure --prefix=/usr
cl make clean; make -j$(nproc)
cd ..
echo -e "\033[1;32m ---------------------- build lxrad nogui -------------------- \033[0m"
cd lxrad_nogui
cl make clean; cl make static -j$(nproc)
cd ..
echo -e "\033[1;32m ---------------------- build simavr ------------------------- \033[0m"
cd simavr
cl make clean; make build-simavr -j$(nproc)
cl ln -sfn ../sim/ simavr/sim/simavr
cd ../
echo -e "\033[1;32m ---------------------- build uCsim -------------------------- \033[0m"
cd uCsim_picsimlab
cl ./config_linux.sh
cl make clean; make -j$(nproc)
cd picsimlab
make clean; make
cl make clean; make
ln -sfn . ucsim
cd ../../
echo -e "\033[1;32m ---------------------- build qemu --------------------- \033[0m"
QEMU_SRC="$PWD/qemu"
if [ ! -d "$QEMU_SRC/.git" ]; then
	mkdir -p "$QEMU_SRC"
	git -C "$QEMU_SRC" init -q
	git -C "$QEMU_SRC" remote add origin "$QEMU_REPO"
fi
git -C "$QEMU_SRC" remote set-url origin "$QEMU_REPO"

qemu_checkout() {
	local ref="${1:?pinned ref required}"
	cl git -C "$QEMU_SRC" fetch --depth 1 origin "$ref"
	cl git -C "$QEMU_SRC" checkout -f -q FETCH_HEAD
	git -C "$QEMU_SRC" clean -fdxq
}

cd qemu
qemu_checkout "$QEMU_STM32_REF"
cl ./build_libqemu-stm32.sh
cd build
cl strip libqemu-stm32.so
cl install -d ../../../lib/qemu/
cl cp libqemu-stm32.so ../../../lib/qemu/
cd ..
qemu_checkout "$QEMU_ESP32_REF"
cl ./build_libqemu-esp32.sh
cd build
cl strip libqemu-xtensa.so
cl cp libqemu-xtensa.so ../../../lib/qemu/
cl strip libqemu-riscv32.so
cl cp libqemu-riscv32.so ../../../lib/qemu/
cd ..
cl install -d ../../lib/qemu/fw
cl cp pc-bios/esp32-v3-rom*.bin pc-bios/esp32c3-rom.bin ../../lib/qemu/fw/
cd ..
echo -e "\033[1;32m ---------------------- build picsimlab nogui ---------------- \033[0m"
cd ../
cl make -C src -f Makefile.NOGUI clean
cl make -C src CXX="ccache g++" -j$(nproc) LIBPATH="../build_all/" -f Makefile.NOGUI
echo -e "\033[1;32m ---------------------- build picsimlab ---------------------- \033[0m"
cl make clean
cl make CXX="ccache g++" -j$(nproc) LIBPATH="../build_all/" FILE=Makefile.static
user=$(whoami)
cl sudo usermod -a -G dialout "$user"
echo -e "\033[1;32m ---------------------- done! -------------------------------------------- \033[0m"
echo -e "\033[1;32m logout your session and login to use serial \033[0m"
if xhost > /dev/null 2>&1 ; then
cd share
ln -sfn ../share/ picsimlab
cd ..
cd lib
ln -sfn ../lib/ picsimlab
cd ..
cd src
ln -sfn ../tools/srtank/srtank srtank
ln -sfn ../tools/espmsim/espmsim espmsim
ln -sfn ../tools/PinViewer/PinViewer PinViewer
ln -sfn ../tools/picsimlab_tool/picsimlab_tool picsimlab_tool
ln -sfn ../tools/psterm/psterm psterm
cd ..
cl ./src/picsimlab
fi
