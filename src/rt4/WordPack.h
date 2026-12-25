#ifndef RT4_WORDPACK_H
#define RT4_WORDPACK_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class HuffmanCodec;
class JagString;

class WordPack : public jvm::JObject {
public:
    static Ref<JagString> CABBAGE;
    static Ref<HuffmanCodec> codec;

    WordPack();
    virtual ~WordPack();

    static void init(Ref<HuffmanCodec> huffmanCodec);
    static int encode(Ref<Buffer> buffer, Ref<JagString> string);

    static void clinit();
};

} // namespace rt4

#endif
