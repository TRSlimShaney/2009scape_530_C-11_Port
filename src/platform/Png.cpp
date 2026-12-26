#include "platform/Png.h"

#include <zlib.h>

#include <algorithm>
#include <cstdio>
#include <vector>

namespace platform {

namespace {

typedef std::vector<uint8_t> Bytes;

void add32(Bytes& bytes, uint32_t value) {
    for (int shift = 24; shift >= 0; shift -= 8) bytes.push_back((uint8_t)(value >> shift));
}

void addChunk(Bytes& file, const char* type, const Bytes& data) {
    add32(file, (uint32_t)data.size());
    const size_t start = file.size();
    file.insert(file.end(), type, type + 4);
    file.insert(file.end(), data.begin(), data.end());
    add32(file, (uint32_t)crc32(0, file.data() + start, (uInt)(file.size() - start)));
}

} // namespace

bool writePng(const std::string& path, const uint32_t* pixels, int width, int height) {
    Bytes header;
    add32(header, (uint32_t)width);
    add32(header, (uint32_t)height);
    for (int value : {8, 2, 0, 0, 0}) header.push_back((uint8_t)value);  // 8 bits each of red, green and blue

    Bytes rows;
    rows.reserve((size_t)height * (width * 3 + 1));
    for (int y = 0; y < height; y++) {
        rows.push_back(0);  // no filter
        for (int x = 0; x < width; x++, pixels++) for (int shift : {16, 8, 0}) rows.push_back((uint8_t)(*pixels >> shift));
    }

    Bytes data = {0x78, 0x01};
    size_t at = 0;
    do {
        const size_t size = std::min<size_t>(65535, rows.size() - at);
        data.push_back(at + size == rows.size() ? 1 : 0);  // the last block?
        for (size_t value : {size, ~size}) {
            data.push_back((uint8_t)value);
            data.push_back((uint8_t)(value >> 8));
        }
        data.insert(data.end(), rows.begin() + at, rows.begin() + at + size);
        at += size;
    } while (at < rows.size());
    add32(data, (uint32_t)adler32(1, rows.data(), (uInt)rows.size()));

    Bytes file = {137, 'P', 'N', 'G', 13, 10, 26, 10};
    addChunk(file, "IHDR", header);
    addChunk(file, "IDAT", data);
    addChunk(file, "IEND", Bytes());
    std::FILE* const out = std::fopen(path.c_str(), "wb");
    if (out == nullptr) return false;
    const bool isWritten = std::fwrite(file.data(), 1, file.size(), out) == file.size();
    return std::fclose(out) == 0 && isWritten;
}

} // namespace platform
