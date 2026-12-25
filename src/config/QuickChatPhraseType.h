#ifndef RT4_QUICKCHATPHRASETYPE_H
#define RT4_QUICKCHATPHRASETYPE_H

#include "jvm/jvm.h"
#include "core/SecondaryNode.h"

namespace rt4 {

class Buffer;
class JagString;
class QuickChatPhrase;

class QuickChatPhraseType : public SecondaryNode {
public:
    static JArray<int> DYNAMIC_COMMAND_ENCODE_BYTES;
    static Ref<JagString> DYNAMIC_VALUE_PLACEHOLDER;
    static JArray<int> DYNAMIC_COMMAND_DECODE_BYTES;
    static Ref<JagString> EMPTY_TEXT;
    static JArray<int> DYNAMIC_COMMAND_PARAM_COUNTS;
    JArray<int> dynamicCommandTypes;
    JArray<int> automaticResponses;
    JArray<JArray<int>> dynamicCommandParams;
    JArray<Ref<JagString>> textSegments;
    bool searchable = true;

    QuickChatPhraseType();
    virtual ~QuickChatPhraseType();

    static Ref<QuickChatPhrase> decodePhrase(Ref<Buffer> buf);
    void encodeMessage(Ref<Buffer> buf, JArray<int> values);
    void decode(Ref<Buffer> buffer);
    void postDecode();
    int getDynamicCommandParam(int paramIndex, int commandIndex);
    int getDynamicCommand(int index);
    int getDynamicCommandCount();
    void decode(Ref<Buffer> buffer, int opcode);
    Ref<JagString> getText();
    Ref<JagString> decodeMessage(Ref<Buffer> buf);

    static void clinit();
};

} // namespace rt4

#endif
