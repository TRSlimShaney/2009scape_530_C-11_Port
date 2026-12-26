#ifndef RT4_QUICKCHATPHRASETYPELIST_H
#define RT4_QUICKCHATPHRASETYPELIST_H

#include <cstdint>

#include "config/ConfigList.h"
#include "core/Array.h"
#include "core/Text.h"

namespace rt4 {

class QuickChatCommandDecoder;
class QuickChatPhraseType;

class QuickChatPhraseTypeList : public ConfigList<QuickChatPhraseTypeList, QuickChatPhraseType> {
public:
    static int archive1PhraseCount;
    static int archive2PhraseCount;

    static void init(Ref<Js5> js5Archive2, Ref<Js5> js5Archive1, Ref<QuickChatCommandDecoder> commandDecoder);
    static Text formatDynamicValue(Array<int> params, int64_t value, int commandType);

private:
    friend class ConfigList;
    static constexpr int GROUP = 1;
    static Array<int8_t> fetch(int id);

    static Ref<Js5> archive2;  // holds the numbers from 32768
    static Ref<QuickChatCommandDecoder> decoder;
};

extern template class ConfigList<QuickChatPhraseTypeList, QuickChatPhraseType>;

} // namespace rt4

#endif
