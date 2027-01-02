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

Array<int8_t> Packing::unpack(const void* bytes, int length, int most) { return unpack({Piece{bytes, length}}, most); }

Array<int8_t> Packing::unpack(const std::vector<Piece>& pieces, int most) {
    if (pieces.empty()) return nullptr;
    const unsigned long long size = ZSTD_getFrameContentSize(pieces[0].at, (size_t)pieces[0].length);
    if (size > (unsigned long long)most) return nullptr;  // so are the numbers for errors
    std::lock_guard<std::mutex> lock(s_lock);
    if (s_unpacker == nullptr) s_unpacker = ZSTD_createDCtx_advanced(MEMORY);
    if (s_unpacker == nullptr) return nullptr;
    const Array<int8_t> plain((int)size);
    if (pieces.size() == 1) {
        const size_t made = ZSTD_decompressDCtx(s_unpacker, plain.data(), (size_t)size, pieces[0].at, (size_t)pieces[0].length);
        return made == (size_t)size ? plain : Array<int8_t>();
    }
    ZSTD_DCtx_reset(s_unpacker, ZSTD_reset_session_and_parameters);
    ZSTD_DCtx_setParameter(s_unpacker, ZSTD_d_stableOutBuffer, 1);  // it is never moved, so no second buffer of its size is needed
    ZSTD_outBuffer out = {plain.data(), (size_t)size, 0};
    size_t left = 1;
    for (const Piece& piece : pieces) {
        ZSTD_inBuffer in = {piece.at, (size_t)piece.length, 0};
        while (in.pos < in.size) {
            const size_t before = in.pos + out.pos;
            left = ZSTD_decompressStream(s_unpacker, &out, &in);
            if (ZSTD_isError(left) || (left != 0 && in.pos + out.pos == before) || (left == 0 && in.pos < in.size)) return nullptr;
        }
    }
    return left == 0 && out.pos == (size_t)size ? plain : Array<int8_t>();
}

} // namespace rt4
