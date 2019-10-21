#!/bin/sh

OUTDIR=$1
INSTALLDIR=$2

rm -rf "${OUTDIR}"
mkdir -p "${OUTDIR}"

VERSION=0.8

URL="https://github.com/hoene/libmysofa/archive/v${VERSION}.zip"
echo "getting libmysofa from ${URL}"

cd ${OUTDIR}
wget ${URL}
curl -Lk $URL #-o "libmysofa.zip"
unzip -q "v${VERSION}.zip" -d .
# unzip -q libmysofa -d .
cd "libmysofa-${VERSION}" # 0.8
cd build
cmake -DCMAKE_BUILD_TYPE=Debug ..
make all
cp -v src/libmysofa.a "${INSTALLDIR}/lib"
cd ..
cp -v src/hrtf/mysofa.h "${INSTALLDIR}/include"