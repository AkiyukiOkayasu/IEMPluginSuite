#!/bin/sh

BITS=$1
INSTALLDIR=$2

rm -rf "${INSTALLDIR}"
mkdir -p "${INSTALLDIR}"

VERSION=1_10_5

URL="https://github.com/live-clones/hdf5/archive/hdf5-${VERSION}.zip"
echo "getting hdf5 from ${URL}"

cd ${INSTALLDIR}
curl -Lk $URL -o "h5.zip"
unzip -q "h5.zip" -d .
cd "hdf5-hdf5-${VERSION}"
mkdir build
cd build
cmake -DCMAKE_BUILD_TYPE=Debug ..
make all

cp -v bin/*lib "${INSTALLDIR}"
cp -v ../src/hdf5.h "${INSTALLDIR}"