#ifndef RT4_QUICKCHATCATTYPE_H
#define RT4_QUICKCHATCATTYPE_H

#include "jvm/jvm.h"
#include "core/SecondaryNode.h"

namespace rt4 {

class Buffer;
class JagString;

class QuickChatCatType : public SecondaryNode {
public:
    JArray<int> phraseShortcuts;
    JArray<int> subcategories;
    JArray<int> subcategoryShortcuts;
    Ref<JagString> description;
    JArray<int> phrases;

    QuickChatCatType();
    virtual ~QuickChatCatType();

    static int unsignedByte(int8_t value);
    void postDecode();
    int getPhraseByShortcut(int shortcut);
    void decode(Ref<Buffer> buffer, int opcode);
    int getSubcategoryByShortcut(int shortcut);
    void decode(Ref<Buffer> buffer);
};

} // namespace rt4

#endif
