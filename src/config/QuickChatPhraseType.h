#ifndef RT4_QUICKCHATPHRASETYPE_H
#define RT4_QUICKCHATPHRASETYPE_H

#include "core/Text.h"
#include "jvm/jvm.h"
#include "config/ConfigType.h"

namespace rt4 {

class Buffer;
class QuickChatPhrase;

class QuickChatPhraseType : public ConfigType {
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
    void postDecode() override;
    int getDynamicCommandParam(int paramIndex, int commandIndex);
    int getDynamicCommand(int index);
    int getDynamicCommandCount();
    Text getText();
    Text decodeMessage(Ref<Buffer> buf);

protected:
    void decodeField(int field, Buffer& buffer) override;
};

} // namespace rt4

#endif
