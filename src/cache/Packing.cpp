#include "cache/Packing.h"

#include <mutex>
#include <new>

#define ZSTD_STATIC_LINKING_ONLY
#include "zstd.h"

namespace rt4 {

int Packing::level = 0;

namespace {

// With new, so that core/MemoryUse.h counts it
void* take(void*, size_t size) { return ::operator new(size, std::nothrow); }
void give(void*, void* block) { ::operator delete(block); }
const ZSTD_customMem MEMORY = {take, give, nullptr};

std::mutex s_lock;  // the sound has a thread of its own
ZSTD_DCtx* s_unpacker = nullptr;  // about 160 KB, kept so that the heap isn't broken up
#ifndef _EE
ZSTD_CCtx* s_packer = nullptr;
#endif

} // namespace

bool Packing::isPacked(const void* bytes, int length) {
    const uint8_t* const at = static_cast<const uint8_t*>(bytes);
    return length > 4 && at[0] == 0x28 && at[1] == 0xB5 && at[2] == 0x2F && at[3] == 0xFD;
}

std::vector<int8_t> Packing::pack(const void* bytes, int length) {
    std::vector<int8_t> packed;
#ifdef _EE  // a PlayStation 2 stores what it makes as it is: what packs would take 200 KB of the program
    (void)bytes, (void)length;
#else
    if (level == 0 || length < 64) return packed;
    std::lock_guard<std::mutex> lock(s_lock);
    if (s_packer == nullptr) s_packer = ZSTD_createCCtx();
    packed.resize(ZSTD_compressBound((size_t)length));
    const size_t made = ZSTD_compressCCtx(s_packer, packed.data(), packed.size(), bytes, (size_t)length, level);
    packed.resize(ZSTD_isError(made) || made > (size_t)length / 16 * 15 ? 0 : made);
#endif
    return packed;
}

Array<int8_t> Packing::unpack(const void* bytes, int length, int most) {
    const unsigned long long size = ZSTD_getFrameContentSize(bytes, (size_t)length);
    if (size > (unsigned long long)most) return nullptr;  // so are the numbers for errors
    std::lock_guard<std::mutex> lock(s_lock);
    if (s_unpacker == nullptr) s_unpacker = ZSTD_createDCtx_advanced(MEMORY);
    if (s_unpacker == nullptr) return nullptr;
    const Array<int8_t> plain((int)size);
    const size_t made = ZSTD_decompressDCtx(s_unpacker, plain.data(), (size_t)size, bytes, (size_t)length);
    return made == (size_t)size ? plain : Array<int8_t>();
}

} // namespace rt4
