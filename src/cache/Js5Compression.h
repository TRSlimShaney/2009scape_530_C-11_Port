#ifndef RT4_JS5COMPRESSION_H
#define RT4_JS5COMPRESSION_H

#include <cstddef>
#include <cstdint>

#include "core/Array.h"


namespace rt4 {

class Js5Compression {
public:
    // Unpacks a group: a byte that says how it is packed, its length, the length unpacked if it is
    // packed at all, and the bytes. Damaged data is thrown as a RuntimeException.
    static Array<int8_t> uncompress(const Array<int8_t>& in);

private:
    // Both fill the output, or less of it if the input ends early.
    static void bunzip2(const uint8_t* in, size_t inLength, uint8_t* out, size_t outLength);  // without the "BZh1"
    static void gunzip(const uint8_t* in, size_t inLength, uint8_t* out, size_t outLength);
};

} // namespace rt4

#endif
