#ifndef RT4_QUICKCHATPHRASETYPE_H
#define RT4_QUICKCHATPHRASETYPE_H

#include "config/ConfigType.h"
#include "core/Array.h"
#include "core/Text.h"

namespace rt4 {

class Buffer;

// A phrase of the quick chat. It can have values to fill in, such as an item or a level: between each two
// pieces of its text is one, with a command that says what kind it is.
class QuickChatPhraseType : public ConfigType {
public:
    Array<Text> textSegments;
    Array<int> dynamicCommandTypes;
    Array<Array<int>> dynamicCommandParams;
    Array<int> automaticResponses;
    bool searchable = true;

    void postDecode() override;
    int getDynamicCommandCount() const { return dynamicCommandTypes == nullptr ? 0 : dynamicCommandTypes.length(); }
    int getDynamicCommand(int index) const;  // -1 when there is none
    int getDynamicCommandParam(int paramIndex, int commandIndex) const;
    Text getText() const;  // with dots for the values

    // A message with the phrase: its values, but not which phrase it is
    void encodeMessage(Buffer& to, const Array<int>& values) const;
    Text decodeMessage(Buffer& from) const;

protected:
    void decodeField(int field, Buffer& buffer) override;
};

} // namespace rt4

#endif
