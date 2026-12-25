#ifndef RT4_QUICKCHATPHRASETYPE_H
#define RT4_QUICKCHATPHRASETYPE_H

#include "core/Text.h"
#include "jvm/jvm.h"
#include "core/SecondaryNode.h"

namespace rt4 {

class Buffer;
class QuickChatPhrase;

class QuickChatPhraseType : public SecondaryNode {
public:
    static JArray<int> DYNAMIC_COMMAND_ENCODE_BYTES;
    static JArray<int> DYNAMIC_COMMAND_DECODE_BYTES;
    static JArray<int> DYNAMIC_COMMAND_PARAM_COUNTS;
    JArray<int> dynamicCommandTypes;
    JArray<int> automaticResponses;
    JArray<JArray<int>> dynamicCommandParams;
    JArray<Text> textSegments;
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
    Text getText();
    Text decodeMessage(Ref<Buffer> buf);

    static void clinit();
};

} // namespace rt4

#endif
