#ifndef RT4_QUICKCHATPHRASE_H
#define RT4_QUICKCHATPHRASE_H

#include "jvm/jvm.h"

namespace rt4 {

class QuickChatPhraseType;

class QuickChatPhrase : public jvm::JObject {
public:
    int id{};
    Ref<QuickChatPhraseType> type;
    JArray<int> values;

    QuickChatPhrase();
    virtual ~QuickChatPhrase();

};

} // namespace rt4

#endif
