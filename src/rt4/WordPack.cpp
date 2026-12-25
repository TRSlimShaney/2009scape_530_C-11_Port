#include "rt4/WordPack.h"

#include "rt4/Buffer.h"
#include "rt4/HuffmanCodec.h"
#include "rt4/JagString.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

Ref<JagString> WordPack::CABBAGE;
Ref<HuffmanCodec> WordPack::codec;

WordPack::WordPack() {
}

WordPack::~WordPack() {
}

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

// static initializers, in Java's textual order
void WordPack::clinit() {
    CABBAGE = JagString::parse(jvm::String("Cabbage"));
}

} // namespace rt4
