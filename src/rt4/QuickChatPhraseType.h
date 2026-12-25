#ifndef RT4_QUICKCHATPHRASETYPE_H
#define RT4_QUICKCHATPHRASETYPE_H

#include "jvm/jvm.h"
#include "rt4/SecondaryNode.h"

namespace rt4 {

class Buffer;
class JagString;
class QuickChatPhrase;

class QuickChatPhraseType : public SecondaryNode {
public:
    static jvm::JArray<int> DYNAMIC_COMMAND_ENCODE_BYTES;
    static jvm::Ref<JagString> DYNAMIC_VALUE_PLACEHOLDER;
    static jvm::JArray<int> DYNAMIC_COMMAND_DECODE_BYTES;
    static jvm::Ref<JagString> EMPTY_TEXT;
    static jvm::JArray<int> DYNAMIC_COMMAND_PARAM_COUNTS;
    jvm::JArray<int> dynamicCommandTypes;
    jvm::JArray<int> automaticResponses;
    jvm::JArray<jvm::JArray<int> > dynamicCommandParams;
    jvm::JArray<jvm::Ref<JagString> > textSegments;
    bool searchable = true;

    QuickChatPhraseType();
    virtual ~QuickChatPhraseType();

    static jvm::Ref<QuickChatPhrase> decodePhrase(jvm::Ref<Buffer> buf);
    void encodeMessage(jvm::Ref<Buffer> buf, jvm::JArray<int> values);
    void decode(jvm::Ref<Buffer> buffer);
    void postDecode();
    int getDynamicCommandParam(int paramIndex, int commandIndex);
    int getDynamicCommand(int index);
    int getDynamicCommandCount();
    void decode(jvm::Ref<Buffer> buffer, int opcode);
    jvm::Ref<JagString> getText();
    jvm::Ref<JagString> decodeMessage(jvm::Ref<Buffer> buf);

    static void clinit();
};

} // namespace rt4

#endif
