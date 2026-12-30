#include "cache/Js5Compression.h"

#include <zlib.h>

#include "cache/Bunzip2.h"
#include "core/Array.h"
#include "core/Errors.h"
#include "core/Buffer.h"

namespace rt4 {

// Data that is damaged, or opened with the wrong key, gives any size up to 2 GB. No group comes near this.
static const int LARGEST = 64 << 20;

Array<int8_t> Js5Compression::uncompress(const Array<int8_t>& in) {
    enum Type { NONE, BZIP2, GZIP };
    Buffer buffer(in);
    const int type = buffer.g1();
    const int length = buffer.g4();
    if (length < 0) throw Error("Bad length");
    if (type == NONE) {
        if (length > in.length() - buffer.offset) throwIndexOutOfBounds(in.length());
        Array<int8_t> out(length);
        buffer.gdata(length, out);
        return out;
    }
    const int outLength = buffer.g4();
    if (outLength < 0 || outLength > LARGEST) throw Error("Bad length");
    Array<int8_t> out(outLength);
    const uint8_t* packed = reinterpret_cast<const uint8_t*>(in.data()) + buffer.offset;
    const size_t packedLength = (size_t)(in.length() - buffer.offset);
    (type == BZIP2 ? bunzip2 : gunzip)(packed, packedLength, reinterpret_cast<uint8_t*>(out.data()), (size_t)outLength);
    return out;
}

void Js5Compression::gunzip(const uint8_t* in, size_t inLength, uint8_t* out, size_t outLength) {
    const size_t header = 10, trailer = 8;
    if (inLength < header + trailer || in[0] != 0x1F || in[1] != 0x8B) throw Error("Invalid GZIP header!");
    if (outLength == 0) return;  // there are such groups, and zlib takes no empty output
    z_stream stream = z_stream();
    if (inflateInit2(&stream, -MAX_WBITS) != Z_OK) throw Error("Can't start zlib");
    stream.next_in = const_cast<Bytef*>(in + header);
    stream.avail_in = (uInt)(inLength - header - trailer);
    stream.next_out = out;
    stream.avail_out = (uInt)outLength;
    const int result = inflate(&stream, Z_FINISH);
    inflateEnd(&stream);
    if (result != Z_STREAM_END && result != Z_OK && result != Z_BUF_ERROR) {
        throw Error("Invalid GZIP compressed data!");
    }
}

void Js5Compression::bunzip2(const uint8_t* in, size_t inLength, uint8_t* out, size_t outLength) { Bunzip2(in, inLength).read(out, outLength); }

} // namespace rt4
