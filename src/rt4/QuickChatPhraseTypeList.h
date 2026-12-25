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
    static Ref<LruHashTable> types;
    static Ref<Js5> archive2;
    static Ref<QuickChatCommandDecoder> decoder;
    static Ref<Js5> archive1;
    static int archive1PhraseCount;
    static int archive2PhraseCount;

    QuickChatPhraseTypeList();
    virtual ~QuickChatPhraseTypeList();

    static void init(Ref<Js5> js5Archive2, Ref<Js5> js5Archive1, Ref<QuickChatCommandDecoder> commandDecoder);
    static Ref<QuickChatPhraseType> get(int id);
    static Ref<JagString> formatDynamicValue(JArray<int> params, int64_t value, int commandType);

    static void clinit();
};

} // namespace rt4

#endif
