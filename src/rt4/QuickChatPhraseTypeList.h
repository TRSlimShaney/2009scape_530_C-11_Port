#ifndef RT4_QUICKCHATPHRASETYPELIST_H
#define RT4_QUICKCHATPHRASETYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;
class Js5;
class LruHashTable;
class QuickChatCommandDecoder;
class QuickChatPhraseType;

class QuickChatPhraseTypeList : public jvm::JObject {
public:
    static jvm::Ref<LruHashTable> types;
    static jvm::Ref<Js5> archive2;
    static jvm::Ref<QuickChatCommandDecoder> decoder;
    static jvm::Ref<Js5> archive1;
    static int archive1PhraseCount;
    static int archive2PhraseCount;

    QuickChatPhraseTypeList();
    virtual ~QuickChatPhraseTypeList();

    static void init(jvm::Ref<Js5> js5Archive2, jvm::Ref<Js5> js5Archive1, jvm::Ref<QuickChatCommandDecoder> commandDecoder);
    static jvm::Ref<QuickChatPhraseType> get(int id);
    static jvm::Ref<JagString> formatDynamicValue(jvm::JArray<int> params, int64_t value, int commandType);

    static void clinit();
};

} // namespace rt4

#endif
