#!/bin/bash -x
. VERSION

VERSION_="${VERSION}_${DATE}"

rm -rf build_all/picsimlab*
git archive --format=tar HEAD > build_all/picsimlab-${VERSION}.tar
cd build_all
git clone https://github.com/lcgamboa/lxrad_nogui.git
echo -e "\033[1;32m ---------------------- build and install lxrad nogui -------------------------- \033[0m"
mv lxrad_nogui lxrad_NOGUI
cd lxrad_NOGUI
git pull
make clean;make -j$(nproc)
sudo make install
cd ..
tar  --delete -f picsimlab-${VERSION}.tar "docs/kicad"
tar  --delete -f picsimlab-${VERSION}.tar "docs/examples"
tar  --delete -f picsimlab-${VERSION}.tar "docs/pdf"
tar  --delete -f picsimlab-${VERSION}.tar "docs/srtank"
tar  --delete -f picsimlab-${VERSION}.tar "docs/espmsim"
tar  --delete --wildcards -f picsimlab-${VERSION}.tar "docs/*.png"
tar  --delete --wildcards -f picsimlab-${VERSION}.tar "docs/*.html"
tar  --delete --wildcards -f picsimlab-${VERSION}.tar "docs/*.pdf"
tar  --delete --wildcards -f picsimlab-${VERSION}.tar "docs/*.css"
gzip -q picsimlab-${VERSION}.tar
mkdir picsimlab-${VERSION}
cd picsimlab-${VERSION}
tar xvfz ../picsimlab-${VERSION}.tar.gz
sed -i 's/src tools\/espmsim tools\/srtank tools\/PinViewer tools\/psterm tools\/picsimlab_tool/src tools\/picsimlab_tool/g' Makefile
mv src/Makefile.static src/Makefile
sed -i 's/lxrad/lxrad_NOGUI/g' src/Makefile
sed -i 's/Linux64_WX/Linux64_NOGUI/g' src/Makefile
sed -i 's/`wx-config --libs` `wx-config --libs stc`/ -lminizip -lpthread/g' src/Makefile
sed -i 's/picsimlab /picsimlab_NOGUI /g' src/Makefile
sed -i 's/picsimlab\.desktop/picsimlab_NOGUI.desktop/g' src/Makefile
sed -i 's/picsimlab\.png/picsimlab_NOGUI.png/g' src/Makefile
mv tools/srtank/Makefile.static tools/srtank/Makefile
mv tools/espmsim/Makefile.static tools/espmsim/Makefile
mv tools/PinViewer/Makefile.static tools/PinViewer/Makefile
mv tools/picsimlab_tool/Makefile.static tools/picsimlab_tool/Makefile
mv tools/psterm/Makefile.static tools/psterm/Makefile
rm -rf share/*/*/*.png
PWD=`pwd`
echo -e "\noverride_dh_auto_build:\n\tmake -j$(nproc) PKG=\"DEB\" $1\n\n" >> debian/rules
echo -e "\noverride_dh_auto_install:\n\tdh_auto_install\n\tinstall -d ${PWD}/debian/picsimlab/usr/lib/picsimlab/ ${PWD}/debian/picsimlab/usr/share/icons/hicolor/64x64/apps/" >> debian/rules
echo -e "\tcp -Rv ../../lib/qemu  ${PWD}/debian/picsimlab/usr/lib/picsimlab/" >> debian/rules
echo -e "\tcp -v share/picsimlab_NOGUI.png ${PWD}/debian/picsimlab/usr/share/icons/hicolor/64x64/apps/\n\n" >> debian/rules
sed -i 's/Depends: gtkwave, gedit, pulseview,/Depends: gpsim,libgcrypt20, /g' debian/control

cd ..
tar cvfz  picsimlab-${VERSION}.tar.gz picsimlab-${VERSION}
mv picsimlab-${VERSION}.tar.gz picsimlab_${VERSION}.orig.tar.gz
cd picsimlab-${VERSION}
debuild -us -uc
cd ..
DESTDIR=release_${VERSION_}
mkdir ../${DESTDIR}
lversion=`lsb_release -d | cut -f2 | sed -e 's/ /_/g' | sed -e 's/\//_/g'`
if [[ -n "$1" ]]; then
	mv picsimlab_${VERSION}-1_amd64.deb  ../${DESTDIR}/picsimlab_NOGUI_${VERSION}_experimetal_${lversion}_amd64.deb
else
	mv picsimlab_${VERSION}-1_amd64.deb  ../${DESTDIR}/picsimlab_NOGUI_${VERSION}_${lversion}_amd64.deb
fi
