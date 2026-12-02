// rt4/WordPack.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/WordPack.h"

#include "rt4/Buffer.h"
#include "rt4/HuffmanCodec.h"
#include "rt4/JagString.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- WordPack --------------------------------------------------------------

jvm::Ref<JagString> WordPack::CABBAGE;
jvm::Ref<HuffmanCodec> WordPack::codec;

WordPack::WordPack() {
}

WordPack::~WordPack() {
}

// client!a.a (Lclient!fi;I)V
void WordPack::init(jvm::Ref<HuffmanCodec> huffmanCodec) {
    WordPack::codec = huffmanCodec;
}

// client!lg.a (ZLclient!wa;Lclient!na;)I
jint WordPack::encode(jvm::Ref<Buffer> buffer, jvm::Ref<JagString> string) {
    jint startOffset = buffer->offset;
    jvm::JArray<jbyte> bytes = string->toByteArray();
    buffer->psmarts(bytes.length());
    buffer->offset += WordPack::codec->encode(bytes.length(), buffer->data, bytes, 0, buffer->offset);
    return buffer->offset - startOffset;
}

// static initializers, in Java's textual order
void WordPack::clinit() {
    CABBAGE = JagString::parse(jvm::String("Cabbage"));
}


} // namespace rt4
