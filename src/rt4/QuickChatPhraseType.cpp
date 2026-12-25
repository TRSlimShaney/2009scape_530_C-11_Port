#include "rt4/QuickChatPhraseType.h"

#include "rt4/Buffer.h"
#include "rt4/JagString.h"
#include "rt4/QuickChatPhrase.h"
#include "rt4/QuickChatPhraseTypeList.h"
#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<int> QuickChatPhraseType::DYNAMIC_COMMAND_ENCODE_BYTES;
jvm::Ref<JagString> QuickChatPhraseType::DYNAMIC_VALUE_PLACEHOLDER;
jvm::JArray<int> QuickChatPhraseType::DYNAMIC_COMMAND_DECODE_BYTES;
jvm::Ref<JagString> QuickChatPhraseType::EMPTY_TEXT;
jvm::JArray<int> QuickChatPhraseType::DYNAMIC_COMMAND_PARAM_COUNTS;

QuickChatPhraseType::QuickChatPhraseType() {
}

QuickChatPhraseType::~QuickChatPhraseType() {
}

jvm::Ref<QuickChatPhrase> QuickChatPhraseType::decodePhrase(jvm::Ref<Buffer> buf) {
    jvm::Ref<QuickChatPhrase> phrase = jvm::jnew<QuickChatPhrase>();
    phrase->id = buf->g2();
    phrase->type = QuickChatPhraseTypeList::get(phrase->id);
    return phrase;
}

void QuickChatPhraseType::encodeMessage(jvm::Ref<Buffer> buf, jvm::JArray<int> values) {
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

void QuickChatPhraseType::decode(jvm::Ref<Buffer> buffer) {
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

void QuickChatPhraseType::decode(jvm::Ref<Buffer> buffer, int opcode) {
    if (opcode == 1) {
        textSegments = buffer->gjstr()->split(60);
        return;
    }
    int count = 0;
    int i = 0;
    if (opcode == 2) {
        count = buffer->g1();
        automaticResponses = jvm::JArray<int>(count);
        for (i = 0; i < count; i++) {
            automaticResponses[i] = buffer->g2();
        }
    } else if (opcode == 3) {
        count = buffer->g1();
        dynamicCommandTypes = jvm::JArray<int>(count);
        dynamicCommandParams = jvm::JArray<jvm::JArray<int> >(count);
        for (i = 0; i < count; i++) {
            int commandType = buffer->g2();
            dynamicCommandTypes[i] = commandType;
            dynamicCommandParams[i] = jvm::JArray<int>(DYNAMIC_COMMAND_PARAM_COUNTS[commandType]);
            for (int j = 0; j < DYNAMIC_COMMAND_PARAM_COUNTS[commandType]; j++) {
                dynamicCommandParams[i][j] = buffer->g2();
            }
        }
    } else if (opcode == 4) {
        searchable = false;
    }
}

jvm::Ref<JagString> QuickChatPhraseType::getText() {
    jvm::Ref<JagString> result = JagString::allocate(80);
    if (textSegments == nullptr) {
        return EMPTY_TEXT;
    }
    result->appendString(textSegments[0]);
    for (int i = 1; i < textSegments.length(); i++) {
        result->appendString(DYNAMIC_VALUE_PLACEHOLDER);
        result->appendString(textSegments[i]);
    }
    return result->compact();
}

jvm::Ref<JagString> QuickChatPhraseType::decodeMessage(jvm::Ref<Buffer> buf) {
    jvm::Ref<JagString> result = JagString::allocate(80);
    if (dynamicCommandTypes != nullptr) {
        for (int i = 0; i < dynamicCommandTypes.length(); i++) {
            result->appendString(textSegments[i]);
            result->appendString(QuickChatPhraseTypeList::formatDynamicValue(dynamicCommandParams[i], buf->gVarLong(DYNAMIC_COMMAND_DECODE_BYTES[dynamicCommandTypes[i]]), dynamicCommandTypes[i]));
        }
    }
    result->appendString(textSegments[textSegments.length() - 1]);
    return result->compact();
}

// static initializers, in Java's textual order
void QuickChatPhraseType::clinit() {
    DYNAMIC_COMMAND_ENCODE_BYTES = jvm::JArray<int>{2, 2, 4, 0, 1, 8, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0};
    DYNAMIC_VALUE_PLACEHOLDER = JagString::parse(jvm::String(")3)3)3"));
    DYNAMIC_COMMAND_DECODE_BYTES = jvm::JArray<int>{2, 2, 4, 2, 1, 8, 4, 1, 4, 4, 2, 1, 1, 1, 4, 1};
    EMPTY_TEXT = JagString::parse(jvm::String(""));
    DYNAMIC_COMMAND_PARAM_COUNTS = jvm::JArray<int>{1, 0, 0, 0, 1, 0, 2, 1, 1, 1, 0, 2, 0, 0, 1, 0};
}

} // namespace rt4
