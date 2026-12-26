#ifndef RT4_QUICKCHATCATTYPE_H
#define RT4_QUICKCHATCATTYPE_H

#include "config/ConfigType.h"
#include "core/UniqueArray.h"
#include "core/Text.h"

namespace rt4 {

class Buffer;

// A menu of the quick chat, with more menus and phrases in it. A shortcut is the character of its key.
class QuickChatCatType : public ConfigType {
public:
    Text description;
    UniqueArray<int> subcategories, subcategoryShortcuts;
    UniqueArray<int> phrases, phraseShortcuts;

    void postDecode() override;
    // The one with that key, or -1
    int getPhraseByShortcut(int shortcut) const;
    int getSubcategoryByShortcut(int shortcut) const;

protected:
    void decodeField(int field, Buffer& buffer) override;
};

} // namespace rt4

#endif
