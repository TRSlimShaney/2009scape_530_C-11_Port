#include "core/WordPack.h"

#include "core/Buffer.h"
#include "core/HuffmanCodec.h"
#include "core/Text.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<HuffmanCodec> WordPack::codec;

void WordPack::init(Ref<HuffmanCodec> huffmanCodec) {
    codec = huffmanCodec;
}

int WordPack::encode(Ref<Buffer> buffer, Text string) {
    int startOffset = buffer->offset;
    JArray<int8_t> bytes = string.toByteArray();
    buffer->psmarts(bytes.length());
    buffer->offset += codec->encode(bytes.length(), buffer->data, bytes, 0, buffer->offset);
    return buffer->offset - startOffset;
}

} // namespace rt4
