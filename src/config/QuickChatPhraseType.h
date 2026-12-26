#ifndef RT4_QUICKCHATPHRASETYPE_H
#define RT4_QUICKCHATPHRASETYPE_H

#include "core/Array.h"
#include "core/Text.h"
#include "config/ConfigType.h"

namespace rt4 {

class Buffer;
class QuickChatPhrase;

class QuickChatPhraseType : public ConfigType {
public:
    static Array<int> DYNAMIC_COMMAND_ENCODE_BYTES;
    static Array<int> DYNAMIC_COMMAND_DECODE_BYTES;
    static Array<int> DYNAMIC_COMMAND_PARAM_COUNTS;
    Array<int> dynamicCommandTypes;
    Array<int> automaticResponses;
    Array<Array<int>> dynamicCommandParams;
    Array<Text> textSegments;
    bool searchable = true;

    QuickChatPhraseType();
    virtual ~QuickChatPhraseType();

    static Ref<QuickChatPhrase> decodePhrase(Ref<Buffer> buf);
    void encodeMessage(Ref<Buffer> buf, Array<int> values);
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
