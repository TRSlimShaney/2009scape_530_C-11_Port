#!/bin/bash
# Makes the module of Straight.c, as straight.irx in the current folder, and straight_irx.o with it for the client. build.sh calls it.
set -e
here=$1 kit=$2
flags="-D_IOP -fno-builtin -G0 -Os -Wall -msoft-float -mno-explicit-relocs -I$kit/ps2sdk/iop/include -I$kit/ps2sdk/common/include"
gcc=$kit/iop/bin/mipsel-none-elf-gcc
"$gcc" $flags -c "$here/Straight.c" -o straight.o
"$gcc" $flags -fno-toplevel-reorder -c "$here/StraightImports.c" -o straight-imports.o
"$gcc" $flags -T"$kit/ps2sdk/iop/startup/linkfile" -o straight.elf straight.o straight-imports.o -nostdlib -dc -r
"$kit/iop/bin/mipsel-none-elf-strip" --strip-unneeded --remove-section=.pdr --remove-section=.comment --remove-section=.mdebug.abi32 --remove-section=.gnu.attributes -o straight-stripped.elf straight.elf
"$kit/ps2sdk/bin/iopfixup" --rb --irx1 --allow-zero-text -o straight.irx straight-stripped.elf
printf '.section .data\n.balign 64\n.global straight_irx\nstraight_irx:\n.incbin "straight.irx"\n.global straight_irx_end\nstraight_irx_end:\n' > straight_irx.s
mips64r5900el-ps2-elf-gcc -G0 -c straight_irx.s -o straight_irx.o
