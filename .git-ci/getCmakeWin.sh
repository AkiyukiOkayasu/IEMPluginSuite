#!/bin/sh


BITS=$1
INSTALLDIR=$2
VERSION=$3

rm -rf "${INSTALLDIR}"
mkdir -p "${INSTALLDIR}"

# echo 'warning: "BITS" is ignored!'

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

URL="https://github.com/Kitware/CMake/releases/download/v${VERSION}/cmake-${VERSION}-${MACHINE}.zip"
echo "getting cmake from ${URL}"

cd ${INSTALLDIR}
curl -Lk $URL -o "cmake.zip"
unzip -q "cmake.zip" -d .


cd -
cp -v "${CMAKE_PATH}" "${INSTALLDIR}"



