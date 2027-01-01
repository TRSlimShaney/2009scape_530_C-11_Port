#!/bin/sh
# Builds the client test for a PlayStation 2 (see main.cpp), and runs it on the PC first, which also makes its pack of files:
#
#   sh ps2/client/build.sh <recording> <folder with the cache/> <folder for what is made>
#
# The recording is what recording::Recorder wrote while a client played. PS2DEV and PS2DEV_DLLS are as for ../build.sh, and CXX
# is a compiler for the PC. The program has a part of the game's files in it: don't pass it on.
set -e
root=$(cd "$(dirname "$0")/../.." && pwd)
[ -f "$1" ] && [ -d "$2" ] && [ -n "$3" ] && [ -n "$PS2DEV" ] && [ -n "$CXX" ] || { sed -n '2,8s/^# \{0,1\}//p' "$0"; exit 1; }
mkdir -p "$3/pc" "$3/ee"
[ "$1" -ef "$3/recording" ] || cp "$1" "$3/recording"
cache=$(cd "$2" && (pwd -W 2>/dev/null || pwd))
cd "$3"
export PATH="${PS2DEV_DLLS:+$PS2DEV_DLLS:}$PS2DEV/ee/bin:$PATH" CXX root
sdk=$PS2DEV/ps2sdk
export common="-O2 -DNDEBUG -DZSTD_DISABLE_ASM -I$root/src -I$root -I$root/third_party/zlib -I$root/third_party/zstd"
export forConsole="$common -G0 -D_EE -ffunction-sections -fdata-sections -I$sdk/ee/include -I$sdk/common/include"

# Files.cpp, Random.cpp, MonotonicClock.cpp and FileOnDisk.cpp have others here in their place.
for folder in core cache config audio graphics graphics/ops world net ui script gamepad client; do ls "$root/src/$folder/"*.cpp; done | grep -v 'core/Files\.cpp\|core/Random\.cpp\|core/MonotonicClock\.cpp\|FileOnDisk\.cpp' > sources
ls "$root/src/CountedHeap.cpp" "$root/ps2/Frame.cpp" "$root/ps2/client/"*.cpp "$root/ps2/client/"*.c "$root/third_party/zlib/"*.c "$root/third_party/zstd/"*/*.c >> sources
compile() {
    name=$(echo "${2#"$root/"}" | tr / _).o
    case $1,$2 in
        pc,*Atomics.c) ;;
        pc,*.c) $CXX -x c $common -fno-sanitize=undefined -c "$2" -o pc/$name;;
        pc,*) $CXX -std=gnu++11 $common -fno-sanitize=undefined -c "$2" -o pc/$name;;
        ee,*.c) mips64r5900el-ps2-elf-gcc $forConsole -c "$2" -o ee/$name;;
        ee,*) mips64r5900el-ps2-elf-g++ -std=gnu++11 $forConsole -c "$2" -o ee/$name;;
    esac
}
export -f compile 2>/dev/null || { echo "run it with bash"; exit 1; }
for kind in pc ee; do xargs -P "${JOBS:-8}" -I{} bash -c "compile $kind {}" < sources; done

case $(uname) in MINGW*|MSYS*) system=-ldbghelp;; *) system=-lpthread;; esac
"$PS2DEV/dvp/bin/dvp-as" "$root/ps2/vu1.vsm" -o vu1.o
printf '#include <stdint.h>\nconst uint32_t functionCount = 0;\nconst struct { uint32_t at; const char* name; } functions[1] = {{0, 0}};\nchar _ftext[1], _etext[1];\n' > none.c
$CXX -x c none.c -c -o pc/none.o
$CXX pc/*.o -o client-test.exe $system
./client-test.exe recording pack vu1.o "$cache/" > gather.txt
./client-test.exe recording pack vu1.o > check.txt
tail -6 check.txt
grep -q ', 0 reads outside the pack' check.txt

# The kit's own rules for the linker, and a place for the pack; without .eh_frame nothing that is thrown could be caught.
sed -e 's/^\( *\)text PT_LOAD.*/&\n  pack PT_LOAD;/' \
    -e 's/^\(.*\)\.gcc_except_table ALIGN.*/\1.gcc_except_table ALIGN(128): { *(.gcc_except_table .gcc_except_table.*) }\n\1.eh_frame ALIGN(8): { KEEP(*crtbegin*.o(.eh_frame)) KEEP(*(EXCLUDE_FILE(*crtend*.o) .eh_frame)) KEEP(*crtend*.o(.eh_frame)) }/' \
    -e 's/^\(.*\)PROVIDE(_heap_size.*/\1.pack PACK_AT : { *(.pack) } :pack\n&/' "$sdk/ee/startup/linkfile" > linkfile
[ "$(grep -c 'eh_frame\|pack' linkfile)" = 3 ] || { echo "the kit's linkfile is another one"; exit 1; }
mips64r5900el-ps2-elf-gcc -G0 -c "$root/ps2/client/data.S" -o ee/data.o -Wa,-I.
packAt=$(printf 0x%x $(( (0x1F00000 - $(wc -c < pack)) & ~127 )))
wrapped=$({ sed -n 's/^TIMED([A-Z]*, \([_A-Za-z0-9]*\))$/\1/p; s/.*__real_\(_Z[_A-Za-z0-9]*\).*/\1/p' "$root/ps2/client/Clocks.cpp"; sed -n 's/^extern "C".* __wrap_\([_A-Za-z0-9]*\)(.*/\1/p' "$root/ps2/client/main.cpp"; } | sort -u | sed 's/^/-Wl,--wrap=/')
link() { mips64r5900el-ps2-elf-g++ -Tlinkfile -O2 -o client-test.elf ee/*.o vu1.o -L"$sdk/ee/lib" -Wl,--gc-sections -Wl,-zmax-page-size=128 -Wl,--defsym=_stack_size=524288 -Wl,--defsym=PACK_AT=$packAt -Wl,--defsym=RealTime=${realTime:-0} $wrapped -ldebug -leedebug -ldraw -lgraph -ldma; }
# Twice: the second time with the names of the functions, which come after them in the program and so don't move them.
echo 'const unsigned functionCount = 0; const struct { unsigned at; const char* name; } functions[1];' > functions.c
mips64r5900el-ps2-elf-gcc -G0 -c functions.c -o ee/functions.o
link
mips64r5900el-ps2-elf-nm -n client-test.elf > names.txt  # for what a crash shows, too
{
    echo 'const struct { unsigned at; const char* name; } functions[] = {'
    mips64r5900el-ps2-elf-nm -nC client-test.elf | awk '$2 ~ /^[tTwW]$/ && $1 >= "00100000" && $1 != last {
        last = at = $1; $1 = $2 = ""; sub(/^ +/, ""); gsub(/\(anonymous namespace\)::/, ""); gsub(/rt4::/, ""); gsub(/std::__cxx11::/, ""); sub(/ \[clone.*/, ""); sub(/\(.*/, ""); if ($0 !~ /operator/) { sub(/<.*/, ""); sub(/^.* /, "") } gsub(/["\\]/, "");
        printf "{0x%s, \"%.28s\"},\n", at, $0 }'
    echo '}; const unsigned functionCount = sizeof functions / sizeof functions[0];'
} > functions.c
mips64r5900el-ps2-elf-gcc -G0 -c functions.c -o ee/functions.o
link
mips64r5900el-ps2-elf-nm -n client-test.elf | grep -i ' [tw] ' > again.txt
grep -i ' [tw] ' names.txt | cmp - again.txt
mips64r5900el-ps2-elf-strip --strip-all client-test.elf
cp client-test.elf client-steady.elf
# And once more for a game that goes as fast as it should (isRealTime in main.cpp)
realTime=1 link
mips64r5900el-ps2-elf-strip --strip-all client-test.elf
mv client-test.elf client-real-time.elf
mv client-steady.elf client-test.elf
! cmp -s client-test.elf client-real-time.elf || { echo "the two programs are the same"; exit 1; }
ls -l client-test.elf client-real-time.elf
