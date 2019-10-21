#!/bin/sh

OUTDIR=$1
INSTALLDIR=$2

rm -rf "${OUTDIR}"
mkdir -p "${OUTDIR}"


URL="https://github.com/hoene/libmysofa.git"
echo "cloning libmysofa from ${URL}"

cd ${OUTDIR}
git clone ${URL}
cd libmysofa
cd build
cmake -DCMAKE_BUILD_TYPE=Debug ..
make all
cp -v src/libmysofa.a "${INSTALLDIR}/lib"
cd ..
cp -v src/hrtf/mysofa.h "${INSTALLDIR}/include"