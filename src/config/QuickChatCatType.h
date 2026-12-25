#ifndef RT4_QUICKCHATCATTYPE_H
#define RT4_QUICKCHATCATTYPE_H

#include "core/Text.h"
#include "jvm/jvm.h"
#include "config/ConfigType.h"

namespace rt4 {

class Buffer;

class QuickChatCatType : public ConfigType {
public:
    JArray<int> phraseShortcuts;
    JArray<int> subcategories;
    JArray<int> subcategoryShortcuts;
    Text description;
    JArray<int> phrases;

    QuickChatCatType();
    virtual ~QuickChatCatType();

    static int unsignedByte(int8_t value);
    void postDecode() override;
    int getPhraseByShortcut(int shortcut);
    int getSubcategoryByShortcut(int shortcut);

protected:
    void decodeField(int field, Buffer& buffer) override;
};

} // namespace rt4

#endif
