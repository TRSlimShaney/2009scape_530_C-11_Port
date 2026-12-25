#ifndef RT4_QUICKCHATCATTYPE_H
#define RT4_QUICKCHATCATTYPE_H

#include "jvm/jvm.h"
#include "rt4/SecondaryNode.h"

namespace rt4 {

class Buffer;
class JagString;

class QuickChatCatType : public SecondaryNode {
public:
    jvm::JArray<int> phraseShortcuts;
    jvm::JArray<int> subcategories;
    jvm::JArray<int> subcategoryShortcuts;
    jvm::Ref<JagString> description;
    jvm::JArray<int> phrases;

    QuickChatCatType();
    virtual ~QuickChatCatType();

    static int unsignedByte(int8_t value);
    void postDecode();
    int getPhraseByShortcut(int shortcut);
    void decode(jvm::Ref<Buffer> buffer, int opcode);
    int getSubcategoryByShortcut(int shortcut);
    void decode(jvm::Ref<Buffer> buffer);
};

} // namespace rt4

#endif
