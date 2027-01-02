#!/bin/bash
# Makes the module of <Name>.c and <Name>Imports.c, as <name>.irx in the current folder, and <name>_irx.o with it for the client.
# build.sh calls it: iop.sh <this folder> <the kit> <Name>
set -e
here=$1 kit=$2 source=$3
name=$(echo "$source" | tr A-Z a-z)
flags="-D_IOP -fno-builtin -G0 -Os -Wall -msoft-float -mno-explicit-relocs -I$kit/ps2sdk/iop/include -I$kit/ps2sdk/common/include"
gcc=$kit/iop/bin/mipsel-none-elf-gcc
"$gcc" $flags -c "$here/$source.c" -o $name.o
"$gcc" $flags -fno-toplevel-reorder -c "$here/${source}Imports.c" -o $name-imports.o
"$gcc" $flags -T"$kit/ps2sdk/iop/startup/linkfile" -o $name.elf $name.o $name-imports.o -nostdlib -dc -r
"$kit/iop/bin/mipsel-none-elf-strip" --strip-unneeded --remove-section=.pdr --remove-section=.comment --remove-section=.mdebug.abi32 --remove-section=.gnu.attributes -o $name-stripped.elf $name.elf
"$kit/ps2sdk/bin/iopfixup" --rb --irx1 --allow-zero-text -o $name.irx $name-stripped.elf
printf ".section .data\n.balign 64\n.global ${name}_irx\n${name}_irx:\n.incbin \"$name.irx\"\n.global ${name}_irx_end\n${name}_irx_end:\n" > ${name}_irx.s
mips64r5900el-ps2-elf-gcc -G0 -c ${name}_irx.s -o ${name}_irx.o
