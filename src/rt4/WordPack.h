#ifndef RT4_WORDPACK_H
#define RT4_WORDPACK_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class HuffmanCodec;
class JagString;

class WordPack : public jvm::JObject {
public:
    static jvm::Ref<JagString> CABBAGE;
    static jvm::Ref<HuffmanCodec> codec;

    WordPack();
    virtual ~WordPack();

    static void init(jvm::Ref<HuffmanCodec> huffmanCodec);
    static int encode(jvm::Ref<Buffer> buffer, jvm::Ref<JagString> string);

    static void clinit();
};

} // namespace rt4

#endif
