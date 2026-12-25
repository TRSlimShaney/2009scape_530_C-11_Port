#include "config/QuickChatPhraseType.h"

#include "config/QuickChatPhrase.h"
#include "config/QuickChatPhraseTypeList.h"
#include "core/Buffer.h"
#include "core/Text.h"
#include "core/SecondaryNode.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

JArray<int> QuickChatPhraseType::DYNAMIC_COMMAND_ENCODE_BYTES;
JArray<int> QuickChatPhraseType::DYNAMIC_COMMAND_DECODE_BYTES;
JArray<int> QuickChatPhraseType::DYNAMIC_COMMAND_PARAM_COUNTS;

QuickChatPhraseType::QuickChatPhraseType() = default;
QuickChatPhraseType::~QuickChatPhraseType() = default;

Ref<QuickChatPhrase> QuickChatPhraseType::decodePhrase(Ref<Buffer> buf) {
    Ref<QuickChatPhrase> phrase = jnew<QuickChatPhrase>();
    phrase->id = buf->g2();
    phrase->type = QuickChatPhraseTypeList::get(phrase->id);
    return phrase;
}

void QuickChatPhraseType::encodeMessage(Ref<Buffer> buf, JArray<int> values) {
    if (dynamicCommandTypes == nullptr) {
        return;
    }
    for (int i = 0; dynamicCommandTypes.length() > i && i < values.length(); i++) {
        int byteCount = DYNAMIC_COMMAND_ENCODE_BYTES[getDynamicCommand(i)];
        if (byteCount > 0) {
            buf->pVarLong(byteCount, (int64_t)values[i]);
        }
    }
}

void QuickChatPhraseType::decode(Ref<Buffer> buffer) {
    while (true) {
        int opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        decode(buffer, opcode);
    }
}

void QuickChatPhraseType::postDecode() {
    if (automaticResponses != nullptr) {
        for (int i = 0; i < automaticResponses.length(); i++) {
            automaticResponses[i] |= 0x8000;
        }
    }
}

int QuickChatPhraseType::getDynamicCommandParam(int paramIndex, int commandIndex) {
    if ((dynamicCommandTypes == nullptr) || (commandIndex < 0) || (commandIndex > dynamicCommandTypes.length())) {
        return -1;
    } else if ((dynamicCommandParams[commandIndex] == nullptr) || (paramIndex < 0) || (paramIndex > dynamicCommandParams[commandIndex].length())) {
        return -1;
    } else {
        return dynamicCommandParams[commandIndex][paramIndex];
    }
}

int QuickChatPhraseType::getDynamicCommand(int index) {
    return (dynamicCommandTypes == nullptr) || (index < 0) || (index > dynamicCommandTypes.length()) ? -1 : dynamicCommandTypes[index];
}

int QuickChatPhraseType::getDynamicCommandCount() {
    return dynamicCommandTypes == nullptr ? 0 : dynamicCommandTypes.length();
}

void QuickChatPhraseType::decode(Ref<Buffer> buffer, int opcode) {
    if (opcode == 1) {
        textSegments = buffer->gjstr().split(60);
        return;
    }
    int count = 0;
    int i = 0;
    if (opcode == 2) {
        count = buffer->g1();
        automaticResponses = JArray<int>(count);
        for (i = 0; i < count; i++) {
            automaticResponses[i] = buffer->g2();
        }
    } else if (opcode == 3) {
        count = buffer->g1();
        dynamicCommandTypes = JArray<int>(count);
        dynamicCommandParams = JArray<JArray<int>>(count);
        for (i = 0; i < count; i++) {
            int commandType = buffer->g2();
            dynamicCommandTypes[i] = commandType;
            dynamicCommandParams[i] = JArray<int>(DYNAMIC_COMMAND_PARAM_COUNTS[commandType]);
            for (int j = 0; j < DYNAMIC_COMMAND_PARAM_COUNTS[commandType]; j++) {
                dynamicCommandParams[i][j] = buffer->g2();
            }
        }
    } else if (opcode == 4) {
        searchable = false;
    }
}

Text QuickChatPhraseType::getText() {
    Text result = "";
    if (textSegments == nullptr) {
        return "";
    }
    result += textSegments[0];
    for (int i = 1; i < textSegments.length(); i++) {
        result += "...";
        result += textSegments[i];
    }
    return result;
}

Text QuickChatPhraseType::decodeMessage(Ref<Buffer> buf) {
    Text result = "";
    if (dynamicCommandTypes != nullptr) {
        for (int i = 0; i < dynamicCommandTypes.length(); i++) {
            result += textSegments[i];
            result += QuickChatPhraseTypeList::formatDynamicValue(dynamicCommandParams[i], buf->gVarLong(DYNAMIC_COMMAND_DECODE_BYTES[dynamicCommandTypes[i]]), dynamicCommandTypes[i]);
        }
    }
    result += textSegments[textSegments.length() - 1];
    return result;
}

void QuickChatPhraseType::clinit() {
    DYNAMIC_COMMAND_ENCODE_BYTES = JArray<int>{2, 2, 4, 0, 1, 8, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0};
    DYNAMIC_COMMAND_DECODE_BYTES = JArray<int>{2, 2, 4, 2, 1, 8, 4, 1, 4, 4, 2, 1, 1, 1, 4, 1};
    DYNAMIC_COMMAND_PARAM_COUNTS = JArray<int>{1, 0, 0, 0, 1, 0, 2, 1, 1, 1, 0, 2, 0, 0, 1, 0};
}

} // namespace rt4
