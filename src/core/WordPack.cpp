#include "core/WordPack.h"

#include "core/Buffer.h"
#include "core/HuffmanCodec.h"
#include "core/JagString.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<JagString> WordPack::CABBAGE;
Ref<HuffmanCodec> WordPack::codec;

void WordPack::init(Ref<HuffmanCodec> huffmanCodec) {
    codec = huffmanCodec;
}

int WordPack::encode(Ref<Buffer> buffer, Ref<JagString> string) {
    int startOffset = buffer->offset;
    JArray<int8_t> bytes = string->toByteArray();
    buffer->psmarts(bytes.length());
    buffer->offset += codec->encode(bytes.length(), buffer->data, bytes, 0, buffer->offset);
    return buffer->offset - startOffset;
}

void WordPack::clinit() {
    CABBAGE = JagString::text("Cabbage");
}

} // namespace rt4
