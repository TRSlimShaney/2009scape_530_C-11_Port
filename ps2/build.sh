#!/bin/sh
# Builds the test program for a PlayStation 2 with a scene in it, and checks it on the PC first:
#
#   sh ps2/build.sh <scene.rt4s> <folder for what is made>
#
# PS2DEV is the folder of the ps2dev kit (github.com/ps2dev/ps2dev). Its programs for Windows need 32-bit MinGW libraries,
# which it doesn't have: PS2DEV_DLLS is a folder with those. CXX is a compiler for the PC; without it there is no check.
set -e
here=$(cd "$(dirname "$0")" && pwd)
[ -f "$1" ] && [ -n "$2" ] && [ -n "$PS2DEV" ] || { sed -n '2,8s/^# \{0,1\}//p' "$0"; exit 1; }
mkdir -p "$2"
[ "$1" -ef "$2/scene.rt4s" ] || cp "$1" "$2/scene.rt4s"
cd "$2"
PATH="${PS2DEV_DLLS:+$PS2DEV_DLLS:}$PS2DEV/ee/bin:$PS2DEV/dvp/bin:$PATH"
sdk=$PS2DEV/ps2sdk
flags="-std=c++11 -O2 -G0 -D_EE -Wall -Wextra -fno-exceptions -fno-rtti -I$sdk/ee/include -I$sdk/common/include"
dvp-as "$here/vu1.vsm" -o vu1.o
if [ -n "$CXX" ]; then
    $CXX -std=c++11 -O2 "$here/Pretend.cpp" "$here/Frame.cpp" -o pretend.exe
    ./pretend.exe scene.rt4s vu1.o pretend.ppm
fi
for name in main Frame; do mips64r5900el-ps2-elf-g++ $flags -c "$here/$name.cpp" -o $name.o; done
mips64r5900el-ps2-elf-gcc -G0 -c "$here/scene.S" -o scene.o -Wa,-I.
mips64r5900el-ps2-elf-g++ -T"$sdk/ee/startup/linkfile" -O2 -o scene-test.elf main.o Frame.o scene.o vu1.o -L"$sdk/ee/lib" -Wl,-zmax-page-size=128 -ldebug -ldraw -lgraph -ldma
mips64r5900el-ps2-elf-strip --strip-all scene-test.elf
ls -l scene-test.elf
