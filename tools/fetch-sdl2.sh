#!/bin/sh
# Windows (MinGW ABI, which is what zig's clang targets): downloads the official SDL2 development
# release, checks its pinned SHA-256 and unpacks the x86_64 headers, import library and DLL into
# third_party/SDL2 (git-ignored). Linux and macOS builds use the system SDL2 (find_package).
set -e
V=2.30.10
SHA256=a7763f9439ea25685b053e9257dac1eac012e5cd0824f1a801b27b1d92ebe321
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="$ROOT/third_party/SDL2"
[ -f "$OUT/VERSION" ] && [ "$(cat "$OUT/VERSION")" = "$V" ] && exit 0
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
TGZ="$TMP/SDL2-devel-$V-mingw.tar.gz"
curl -sSfL -o "$TGZ" "https://github.com/libsdl-org/SDL/releases/download/release-$V/SDL2-devel-$V-mingw.tar.gz"
echo "$SHA256  $TGZ" | sha256sum -c -
tar -xzf "$TGZ" -C "$TMP"
rm -rf "$OUT"
mkdir -p "$OUT"
SRC="$TMP/SDL2-$V/x86_64-w64-mingw32"
cp -r "$SRC/include" "$SRC/lib" "$SRC/bin" "$OUT/"
cp "$TMP/SDL2-$V/LICENSE.txt" "$OUT/"
echo "$V" > "$OUT/VERSION"
echo "SDL2 $V -> $OUT"
