// rt4/QuickChatCatType.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/QuickChatCatType.h"

#include "rt4/Buffer.h"
#include "rt4/JagString.h"
#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- QuickChatCatType ------------------------------------------------------

QuickChatCatType::QuickChatCatType() {
}

QuickChatCatType::~QuickChatCatType() {
}

// client!si.a (ZB)I
jint QuickChatCatType::unsignedByte(jbyte value) {
    return value & 0xFF;
}

// client!bc.d (I)V
void QuickChatCatType::postDecode() {
    jint i = 0;
    if (this->phrases != nullptr) {
        for (i = 0; i < this->phrases.length(); i++) {
            this->phrases[i] |= 0x8000;
        }
    }
    if (this->subcategories != nullptr) {
        for (i = 0; i < this->subcategories.length(); i++) {
            this->subcategories[i] |= 0x8000;
        }
    }
}

// client!bc.c (II)I
jint QuickChatCatType::getPhraseByShortcut(jint shortcut) {
    if (this->phrases == nullptr) {
        return -1;
    }
    for (jint i = 0; i < this->phrases.length(); i++) {
        if (shortcut == this->phraseShortcuts[i]) {
            return this->phrases[i];
        }
    }
    return -1;
}

// client!bc.a (Lclient!wa;II)V
void QuickChatCatType::decode(jvm::Ref<Buffer> buffer, jint opcode) {
    if (opcode == 1) {
        this->description = buffer->gjstr();
        return;
    }
    jint count = 0;
    jint i = 0;
    if (opcode == 2) {
        count = buffer->g1();
        this->subcategories = jvm::JArray<jint>(count);
        this->subcategoryShortcuts = jvm::JArray<jint>(count);
        for (i = 0; i < count; i++) {
            this->subcategories[i] = buffer->g2();
            this->subcategoryShortcuts[i] = QuickChatCatType::unsignedByte(buffer->g1b());
        }
    } else if (opcode == 3) {
        count = buffer->g1();
        this->phrases = jvm::JArray<jint>(count);
        this->phraseShortcuts = jvm::JArray<jint>(count);
        for (i = 0; i < count; i++) {
            this->phrases[i] = buffer->g2();
            this->phraseShortcuts[i] = QuickChatCatType::unsignedByte(buffer->g1b());
        }
    } else if (opcode == 4) {
    }
}

// client!bc.a (BI)I
jint QuickChatCatType::getSubcategoryByShortcut(jint shortcut) {
    if (this->subcategories == nullptr) {
        return -1;
    }
    for (jint i = 0; i < this->subcategories.length(); i++) {
        if (this->subcategoryShortcuts[i] == shortcut) {
            return this->subcategories[i];
        }
    }
    return -1;
}

// client!bc.a (Lclient!wa;B)V
void QuickChatCatType::decode(jvm::Ref<Buffer> buffer) {
    while (true) {
        jint opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        this->decode(buffer, opcode);
    }
}


} // namespace rt4
