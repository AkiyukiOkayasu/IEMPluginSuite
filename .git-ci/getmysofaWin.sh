#!/bin/sh

INSTALLDIR=$1

rm -rf "${INSTALLDIR}"
mkdir -p "${INSTALLDIR}"

VERSION=0.8

URL="https://github.com/hoene/libmysofa/archive/v${VERSION}.zip"
echo "getting libmysofa from ${URL}"

cd ${INSTALLDIR}
curl -Lk $URL -o "libmysofa.zip"
unzip -q "libmysofa.zip" -d .
cd "libmysofa-${VERSION}" # 0.8
cd build
cmake -DCMAKE_BUILD_TYPE=Debug ..
make all
cp -v src/libmysofa.a "${INSTALLDIR}"
cd ..
cp -v src/hrtf/mysofa.h "${INSTALLDIR}"