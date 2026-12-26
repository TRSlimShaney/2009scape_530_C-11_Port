#ifndef RT4_QUICKCHATPHRASE_H
#define RT4_QUICKCHATPHRASE_H

#include "core/Array.h"


namespace rt4 {

class QuickChatPhraseType;

class QuickChatPhrase : public Object {
public:
    int id{};
    Ref<QuickChatPhraseType> type;
    Array<int> values;

    QuickChatPhrase();
    virtual ~QuickChatPhrase();
};

} // namespace rt4

#endif
