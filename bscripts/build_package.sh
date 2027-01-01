#!/bin/bash -x
. VERSION

VERSION_="${VERSION}_${DATE}"

rm -rf build_all/picsimlab*
git archive --format=tar HEAD > build_all/picsimlab-${VERSION}.tar
cd build_all
for path in docs/kicad docs/examples docs/pdf docs/srtank docs/espmsim; do
  tar --delete -f picsimlab-${VERSION}.tar "$path" 2>/dev/null || true
done
for pattern in 'docs/*.png' 'docs/*.html' 'docs/*.pdf' 'docs/*.css'; do
  tar --delete --wildcards -f picsimlab-${VERSION}.tar "$pattern" 2>/dev/null || true
done
gzip -q picsimlab-${VERSION}.tar
mkdir picsimlab-${VERSION}
cd picsimlab-${VERSION}
tar xvfz ../picsimlab-${VERSION}.tar.gz
mv src/Makefile.static src/Makefile
mv tools/srtank/Makefile.static tools/srtank/Makefile
mv tools/espmsim/Makefile.static tools/espmsim/Makefile
mv tools/PinViewer/Makefile.static tools/PinViewer/Makefile
mv tools/psterm/Makefile.static tools/psterm/Makefile
mv tools/picsimlab_tool/Makefile.static tools/picsimlab_tool/Makefile
PWD=`pwd`
echo -e "\noverride_dh_auto_build:\n\tmake -j$(nproc) PKG=\"DEB\" $1\n\n" >> debian/rules
echo -e "\noverride_dh_auto_install:\n\tdh_auto_install" >> debian/rules
echo -e "\tmake -C src -f Makefile.NOGUI LIBPATH=../../ PKG=\"DEB\" clean" >> debian/rules
echo -e "\tmake -C src -f Makefile.NOGUI LIBPATH=../../ PKG=\"DEB\" $1 -j$(nproc)" >> debian/rules
echo -e "\tmake -C src -f Makefile.NOGUI LIBPATH=../../ PKG=\"DEB\" DESTDIR=${PWD}/debian/picsimlab install" >> debian/rules
echo -e "\tinstall -d ${PWD}/debian/picsimlab/usr/lib/picsimlab/" >> debian/rules
echo -e "\tcp -Rv ../../lib/qemu  ${PWD}/debian/picsimlab/usr/lib/picsimlab/\n\n" >> debian/rules
sed -i 's/gtkwave/gtkwave,gpsim,libgcrypt20/g' debian/control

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
	mv picsimlab_${VERSION}-1_amd64.deb  ../${DESTDIR}/PICSimLab_${VERSION_}_${lversion}_experimental_amd64.deb
else
	mv picsimlab_${VERSION}-1_amd64.deb  ../${DESTDIR}/PICSimLab_${VERSION_}_${lversion}_amd64.deb
fi
