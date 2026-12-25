#ifndef RT4_WORDPACK_H
#define RT4_WORDPACK_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class HuffmanCodec;

class WordPack {
public:
    static Ref<HuffmanCodec> codec;

    static void init(Ref<HuffmanCodec> huffmanCodec);
    static int encode(Ref<Buffer> buffer, Text string);
};

} // namespace rt4

#endif
