#include "rt4/QuickChatCatType.h"

#include "rt4/Buffer.h"
#include "rt4/JagString.h"
#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

QuickChatCatType::QuickChatCatType() {
}

QuickChatCatType::~QuickChatCatType() {
}

int QuickChatCatType::unsignedByte(int8_t value) {
    return value & 0xFF;
}

void QuickChatCatType::postDecode() {
    int i = 0;
    if (phrases != nullptr) {
        for (i = 0; i < phrases.length(); i++) {
            phrases[i] |= 0x8000;
        }
    }
    if (subcategories != nullptr) {
        for (i = 0; i < subcategories.length(); i++) {
            subcategories[i] |= 0x8000;
        }
    }
}

int QuickChatCatType::getPhraseByShortcut(int shortcut) {
    if (phrases == nullptr) {
        return -1;
    }
    for (int i = 0; i < phrases.length(); i++) {
        if (shortcut == phraseShortcuts[i]) {
            return phrases[i];
        }
    }
    return -1;
}

void QuickChatCatType::decode(jvm::Ref<Buffer> buffer, int opcode) {
    if (opcode == 1) {
        description = buffer->gjstr();
        return;
    }
    int count = 0;
    int i = 0;
    if (opcode == 2) {
        count = buffer->g1();
        subcategories = jvm::JArray<int>(count);
        subcategoryShortcuts = jvm::JArray<int>(count);
        for (i = 0; i < count; i++) {
            subcategories[i] = buffer->g2();
            subcategoryShortcuts[i] = unsignedByte(buffer->g1b());
        }
    } else if (opcode == 3) {
        count = buffer->g1();
        phrases = jvm::JArray<int>(count);
        phraseShortcuts = jvm::JArray<int>(count);
        for (i = 0; i < count; i++) {
            phrases[i] = buffer->g2();
            phraseShortcuts[i] = unsignedByte(buffer->g1b());
        }
    } else if (opcode == 4) {
    }
}

int QuickChatCatType::getSubcategoryByShortcut(int shortcut) {
    if (subcategories == nullptr) {
        return -1;
    }
    for (int i = 0; i < subcategories.length(); i++) {
        if (subcategoryShortcuts[i] == shortcut) {
            return subcategories[i];
        }
    }
    return -1;
}

void QuickChatCatType::decode(jvm::Ref<Buffer> buffer) {
    while (true) {
        int opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        decode(buffer, opcode);
    }
}

} // namespace rt4
