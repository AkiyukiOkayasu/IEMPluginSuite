#!/bin/sh

BITS=$1
INSTALLDIR=$2
CMAKE_DIR=$3
CMAKE_VERSION=$4

VERSION=1_10_5

rm -rf "${INSTALLDIR}"
mkdir -p "${INSTALLDIR}"




# if [ "x${bits}" = "x" ]; then bits="32 64"; fi
# MACHINE="UNDEFINED"
# if [ "x${BITS}" = "x64" ]; then
#     MACHINE=win64-x64
#     echo "MACHINE: ${MACHINE}"    
# elif [ "x${BITS}" = "x32" ]; then
#     MACHINE=win32-x86
#     echo "MACHINE: ${MACHINE}"
# else
#     echo "Invalid number of bits"
# fi
# CMAKE_BINARY="${CMAKE_DIR}/cmake-${CMAKE_VERSION}-${MACHINE}/bin/cmake.exe"

# ls -l ${CMAKE_DIR}
# ls -l ${CMAKE_DIR}/cmake-${CMAKE_VERSION}-${MACHINE}
# ls -l ${CMAKE_DIR}/cmake-${CMAKE_VERSION}-${MACHINE}/bin/

URL="https://github.com/live-clones/hdf5/archive/hdf5-${VERSION}.zip"
echo "getting hdf5 from ${URL}"

cd ${INSTALLDIR}
curl -Lk $URL -o "h5.zip"
unzip -q "h5.zip" -d .
cd "hdf5-hdf5-${VERSION}"
mkdir build
cd build
mkdir build_results





echo "# the name of the target operating system
SET(CMAKE_SYSTEM_NAME Windows)

# which compilers to use for C and C++
SET(CMAKE_C_COMPILER i586-mingw32msvc-gcc)
SET(CMAKE_CXX_COMPILER i586-mingw32msvc-g++)
SET(CMAKE_RC_COMPILER i586-mingw32msvc-windres)

# here is the target environment located
# SET(CMAKE_FIND_ROOT_PATH  /usr/i586-mingw32msvc /home/alex/mingw-install )
SET(CMAKE_FIND_ROOT_PATH  /usr/i586-mingw32msvc)

# adjust the default behaviour of the FIND_XXX() commands:
# search headers and libraries in the target environment, search
# programs in the host environment
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
" > ~/Toolchain-mingw32.cmake

cmake -DCMAKE_TOOLCHAIN_FILE=~/Toolchain-mingw32.cmake -DCMAKE_INSTALL_PREFIX=build_results ..

echo "build_results:"

ls -l build_results

make all
cp -v build_results/*lib "${INSTALLDIR}" # TODO: headers



# ${CMAKE_BINARY} -DCMAKE_BUILD_TYPE=Debug ..
# make all

# cp -v bin/*lib "${INSTALLDIR}"
# cp -v ../src/hdf5.h "${INSTALLDIR}"