// rt4/QuickChatPhraseType.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- QuickChatPhraseType ---------------------------------------------------

jvm::JArray<jint> QuickChatPhraseType::DYNAMIC_COMMAND_ENCODE_BYTES;
jvm::Ref<JagString> QuickChatPhraseType::DYNAMIC_VALUE_PLACEHOLDER;
jvm::JArray<jint> QuickChatPhraseType::DYNAMIC_COMMAND_DECODE_BYTES;
jvm::Ref<JagString> QuickChatPhraseType::EMPTY_TEXT;
jvm::JArray<jint> QuickChatPhraseType::DYNAMIC_COMMAND_PARAM_COUNTS;

QuickChatPhraseType::QuickChatPhraseType() {
}

QuickChatPhraseType::~QuickChatPhraseType() {
}

// client!vh.a (ILclient!wa;)Lclient!bd;
jvm::Ref<QuickChatPhrase> QuickChatPhraseType::decodePhrase(jvm::Ref<Buffer> buf) {
    jvm::Ref<QuickChatPhrase> phrase = jvm::jnew<QuickChatPhrase>();
    phrase->id = buf->g2();
    phrase->type = QuickChatPhraseTypeList::get(phrase->id);
    return phrase;
}

// client!cb.a (Lclient!wa;[IZ)V
void QuickChatPhraseType::encodeMessage(jvm::Ref<Buffer> buf, jvm::JArray<jint> values) {
    if (this->dynamicCommandTypes == nullptr) {
        return;
    }
    for (jint i = 0; this->dynamicCommandTypes.length() > i && i < values.length(); i++) {
        jint byteCount = QuickChatPhraseType::DYNAMIC_COMMAND_ENCODE_BYTES[this->getDynamicCommand(i)];
        if (byteCount > 0) {
            buf->pVarLong(byteCount, (jlong)values[i]);
        }
    }
}

// client!cb.a (Lclient!wa;I)V
void QuickChatPhraseType::decode(jvm::Ref<Buffer> buffer) {
    while (true) {
        jint opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        this->decode(buffer, opcode);
    }
}

// client!cb.e (I)V
void QuickChatPhraseType::postDecode() {
    if (this->automaticResponses != nullptr) {
        for (jint i = 0; i < this->automaticResponses.length(); i++) {
            this->automaticResponses[i] |= 0x8000;
        }
    }
}

// client!cb.a (III)I
jint QuickChatPhraseType::getDynamicCommandParam(jint paramIndex, jint commandIndex) {
    if ((this->dynamicCommandTypes == nullptr) || (commandIndex < 0) || (commandIndex > this->dynamicCommandTypes.length())) {
        return -1;
    } else if ((this->dynamicCommandParams[commandIndex] == nullptr) || (paramIndex < 0) || (paramIndex > this->dynamicCommandParams[commandIndex].length())) {
        return -1;
    } else {
        return this->dynamicCommandParams[commandIndex][paramIndex];
    }
}

// client!cb.c (II)I
jint QuickChatPhraseType::getDynamicCommand(jint index) {
    return (this->dynamicCommandTypes == nullptr) || (index < 0) || (index > this->dynamicCommandTypes.length()) ? -1 : this->dynamicCommandTypes[index];
}

// client!cb.a (Z)I
jint QuickChatPhraseType::getDynamicCommandCount() {
    return this->dynamicCommandTypes == nullptr ? 0 : this->dynamicCommandTypes.length();
}

// client!cb.a (Lclient!wa;II)V
void QuickChatPhraseType::decode(jvm::Ref<Buffer> buffer, jint opcode) {
    if (opcode == 1) {
        this->textSegments = buffer->gjstr()->split(60);
        return;
    }
    jint count = 0;
    jint i = 0;
    if (opcode == 2) {
        count = buffer->g1();
        this->automaticResponses = jvm::JArray<jint>(count);
        for (i = 0; i < count; i++) {
            this->automaticResponses[i] = buffer->g2();
        }
    } else if (opcode == 3) {
        count = buffer->g1();
        this->dynamicCommandTypes = jvm::JArray<jint>(count);
        this->dynamicCommandParams = jvm::JArray<jvm::JArray<jint> >(count);
        for (i = 0; i < count; i++) {
            jint commandType = buffer->g2();
            this->dynamicCommandTypes[i] = commandType;
            this->dynamicCommandParams[i] = jvm::JArray<jint>(QuickChatPhraseType::DYNAMIC_COMMAND_PARAM_COUNTS[commandType]);
            for (jint j = 0; j < QuickChatPhraseType::DYNAMIC_COMMAND_PARAM_COUNTS[commandType]; j++) {
                this->dynamicCommandParams[i][j] = buffer->g2();
            }
        }
    } else if (opcode == 4) {
        this->searchable = false;
    }
}

// client!cb.f (I)Lclient!na;
jvm::Ref<JagString> QuickChatPhraseType::getText() {
    jvm::Ref<JagString> result = JagString::allocate(80);
    if (this->textSegments == nullptr) {
        return QuickChatPhraseType::EMPTY_TEXT;
    }
    result->appendString(this->textSegments[0]);
    for (jint i = 1; i < this->textSegments.length(); i++) {
        result->appendString(QuickChatPhraseType::DYNAMIC_VALUE_PLACEHOLDER);
        result->appendString(this->textSegments[i]);
    }
    return result->compact();
}

// client!cb.a (ILclient!wa;)Lclient!na;
jvm::Ref<JagString> QuickChatPhraseType::decodeMessage(jvm::Ref<Buffer> buf) {
    jvm::Ref<JagString> result = JagString::allocate(80);
    if (this->dynamicCommandTypes != nullptr) {
        for (jint i = 0; i < this->dynamicCommandTypes.length(); i++) {
            result->appendString(this->textSegments[i]);
            result->appendString(QuickChatPhraseTypeList::formatDynamicValue(this->dynamicCommandParams[i], buf->gVarLong(QuickChatPhraseType::DYNAMIC_COMMAND_DECODE_BYTES[this->dynamicCommandTypes[i]]), this->dynamicCommandTypes[i]));
        }
    }
    result->appendString(this->textSegments[this->textSegments.length() - 1]);
    return result->compact();
}

// static initializers, in Java's textual order
void QuickChatPhraseType::clinit() {
    DYNAMIC_COMMAND_ENCODE_BYTES = jvm::JArray<jint>{2, 2, 4, 0, 1, 8, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0};
    DYNAMIC_VALUE_PLACEHOLDER = JagString::parse(jvm::String(")3)3)3"));
    DYNAMIC_COMMAND_DECODE_BYTES = jvm::JArray<jint>{2, 2, 4, 2, 1, 8, 4, 1, 4, 4, 2, 1, 1, 1, 4, 1};
    EMPTY_TEXT = JagString::parse(jvm::String(""));
    DYNAMIC_COMMAND_PARAM_COUNTS = jvm::JArray<jint>{1, 0, 0, 0, 1, 0, 2, 1, 1, 1, 0, 2, 0, 0, 1, 0};
}


} // namespace rt4
