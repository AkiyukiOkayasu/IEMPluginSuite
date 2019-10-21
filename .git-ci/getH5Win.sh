#!/bin/sh

BITS=$1
INSTALLDIR=$2
CMAKE_DIR=$3
CMAKE_VERSION=$4

VERSION=1_10_5

rm -rf "${INSTALLDIR}"
mkdir -p "${INSTALLDIR}"


if [ "x${bits}" = "x" ]; then bits="32 64"; fi
MACHINE="UNDEFINED"
if [ "x${BITS}" = "x64" ]; then
    MACHINE=win64-x64
    echo "MACHINE: ${MACHINE}"    
elif [ "x${BITS}" = "x32" ]; then
    MACHINE=win32-x86
    echo "MACHINE: ${MACHINE}"
else
    echo "Invalid number of bits"
fi
CMAKE_BINARY="${CMAKE_DIR}/cmake/cmake-${CMAKE_VERSION}-${MACHINE}/bin/cmake.exe"

ls -l ${CMAKE_DIR}
ls -l ${CMAKE_DIR}/cmake/cmake-${CMAKE_VERSION}-${MACHINE}
ls -l ${CMAKE_DIR}/cmake/cmake-${CMAKE_VERSION}-${MACHINE}/bin/

URL="https://github.com/live-clones/hdf5/archive/hdf5-${VERSION}.zip"
echo "getting hdf5 from ${URL}"

cd ${INSTALLDIR}
curl -Lk $URL -o "h5.zip"
unzip -q "h5.zip" -d .
cd "hdf5-hdf5-${VERSION}"
mkdir build
cd build
${CMAKE_BINARY} -DCMAKE_BUILD_TYPE=Debug ..
make all

cp -v bin/*lib "${INSTALLDIR}"
cp -v ../src/hdf5.h "${INSTALLDIR}"