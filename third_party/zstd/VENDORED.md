# zstd (vendored)

zstd 1.5.7, https://github.com/facebook/zstd/releases/download/v1.5.7/zstd-1.5.7.tar.gz
SHA-256 of the tarball: eb33e51f49a15e023950cd7825ca74a4a2b43db8354825ac24fc1b7ee09e6fa3

Only `lib/common`, `lib/compress`, `lib/decompress` and the two headers they need are kept (what
`TextureCache` needs), without the assembly (`ZSTD_DISABLE_ASM`) and built without threads.
Files are unmodified copies from the tarball. License: see LICENSE (BSD).
