#!/bin/bash
# Builds the client for a PlayStation 2, as <folder>/rt4.elf:
#
#   bash ps2/game/build.sh <folder for what is made>
#
# PS2DEV and PS2DEV_DLLS are as for ../build.sh; ninja has to be there, too. What hasn't changed isn't made again.
set -e
root=$(cd "$(dirname "$0")/../.." && (pwd -W 2>/dev/null || pwd))
[ -n "$1" ] && [ -n "$PS2DEV" ] || { sed -n '2,6s/^# \{0,1\}//p' "$0"; exit 1; }
mkdir -p "$1"
cd "$1"
kit=$(cd "$PS2DEV" && (pwd -W 2>/dev/null || pwd))
export PATH="${PS2DEV_DLLS:+$PS2DEV_DLLS:}$PS2DEV/ee/bin:$PATH"
sdk=$kit/ps2sdk

# The kit's own rules for the linker; without .eh_frame nothing that is thrown could be caught. Atomics.c's functions are together,
# for Ticks.cpp.
sed -e 's/^\(.*\)\.gcc_except_table ALIGN.*/\1.gcc_except_table ALIGN(128): { *(.gcc_except_table .gcc_except_table.*) }\n\1.eh_frame ALIGN(8): { KEEP(*crtbegin*.o(.eh_frame)) KEEP(*(EXCLUDE_FILE(*crtend*.o) .eh_frame)) KEEP(*crtend*.o(.eh_frame)) }/' \
    -e '0,/\*(\.text/s/\*(\.text/AtomicsStart = .; *Atomics.c.o(.text .text.*) AtomicsEnd = .;\n\t\t&/' "$sdk/ee/startup/linkfile" > linkfile.new
[ "$(grep -c 'eh_frame\|AtomicsEnd' linkfile.new)" = 2 ] || { echo "the kit's linkfile is another one"; exit 1; }
cmp -s linkfile.new linkfile || cp linkfile.new linkfile

sources=$(cd "$root"
    for folder in core cache config audio graphics graphics/ops world net ui script gamepad client; do ls src/$folder/*.cpp; done | grep -v 'core/Files\.cpp\|core/Random\.cpp\|core/MonotonicClock\.cpp\|FileOnDisk\.cpp'
    ls src/CountedHeap.cpp ps2/Frame.cpp ps2/client/{Atomics.c,Chain.cpp,Live.cpp,Memory.cpp,Missing.cpp,Screen.cpp,Smooth.cpp} ps2/game/*.cpp third_party/zlib/*.c third_party/zstd/*/*.c)
{
    echo "flags = ${PROFILE:+-DPROFILE }-O2 -fno-math-errno -DNDEBUG -DZSTD_DISABLE_ASM -G0 -D_EE -ffunction-sections -fdata-sections -I$root/src -I$root -I$root/third_party/zlib -I$root/third_party/zstd -I$sdk/ee/include -I$sdk/common/include -I$sdk/ports/include"
    # Linked without the optimization across the kit's libraries: that would pass by what is wrapped. libps2_drivers has the TCP/IP twice,
    # here and on the second processor, so libps2ip comes before it.
    echo "libraries = -L$sdk/ee/lib -L$sdk/ports/lib -Wl,--gc-sections -Wl,-zmax-page-size=128 -Wl,--defsym=_stack_size=524288 -Wl,--wrap=pte_osThreadCreate -Wl,--wrap=NetManRegisterNetworkStack -lps2ip -lnetman -lps2_drivers -laudsrv -lpadx -lpad -lfileXio -lpatches -ldebug -leedebug -ldraw -lgraph -ldma"
    printf 'rule c\n  command = mips64r5900el-ps2-elf-gcc $flags -MMD -MF $out.d -c $in -o $out\n  depfile = $out.d\n  deps = gcc\n'
    printf 'rule cxx\n  command = mips64r5900el-ps2-elf-g++ -std=gnu++11 $flags $guards -MMD -MF $out.d -c $in -o $out\n  depfile = $out.d\n  deps = gcc\n'
    printf 'rule small\n  command = mips64r5900el-ps2-elf-g++ -std=gnu++11 $flags $guards -Os -MMD -MF $out.d -c $in -o $out\n  depfile = $out.d\n  deps = gcc\n'
    printf "rule vu\n  command = $kit/dvp/bin/dvp-as \$in -o \$out\n"
    printf 'rule link\n  command = mips64r5900el-ps2-elf-g++ -fno-lto -fno-use-linker-plugin -Tlinkfile -O2 -o $out @$out.rsp $libraries\n  rspfile = $out.rsp\n  rspfile_content = $in\n'
    printf 'rule strip\n  command = mips64r5900el-ps2-elf-strip --strip-all $in -o $out\n'
    printf "rule iop\n  command = bash $root/ps2/game/iop.sh $root/ps2/game $kit \$module\n"
    for module in Straight Chip; do
        echo "build $(echo $module | tr A-Z a-z)_irx.o: iop | ${root/:/\$:}/ps2/game/$module.c ${root/:/\$:}/ps2/game/${module}Imports.c ${root/:/\$:}/ps2/game/iop.sh"
        echo "  module = $module"
    done
    objects="vu1.o straight_irx.o chip_irx.o"
    echo "build vu1.o: vu ${root/:/\$:}/ps2/vu1.vsm"
    for source in $sources; do
        object=o/$(echo "$source" | tr / _).o
        case $source in
            *.c) rule=c;;
            src/config/*|src/net/*|src/gamepad/*|src/client/*|src/world/WorldMap*|src/ui/PortMenu*|ps2/game/main.cpp|ps2/game/Internet.cpp|ps2/game/Modules.cpp|ps2/game/Typing.cpp) rule=small;;  # a smaller program leaves more memory, and this hardly runs
            *) rule=cxx;;
        esac
        echo "build $object: $rule ${root/:/\$:}/$source"
        # Only the game's thread runs these: each use of a static object in a function needn't ask whether another one is making it
        case $source in src/graphics/*|src/world/*|src/ui/*|src/script/*|src/gamepad/*|src/client/*|src/config/*) echo "  guards = -fno-threadsafe-statics";; esac
        objects="$objects $object"
    done
    echo "build rt4-names.elf: link $objects | linkfile"
    echo "build rt4.elf: strip rt4-names.elf"
    echo "default rt4.elf"
} > build.ninja
ninja ${JOBS:+-j$JOBS}
ls -l rt4.elf
