#include "config/QuickChatCatType.h"

#include <cstdint>

#include "core/Array.h"
#include "core/Buffer.h"
#include "core/Text.h"
#include "core/SecondaryNode.h"

namespace rt4 {

QuickChatCatType::QuickChatCatType() = default;
QuickChatCatType::~QuickChatCatType() = default;

int QuickChatCatType::unsignedByte(int8_t value) {
    return value & 0xFF;
}

void QuickChatCatType::postDecode() {
    if (id < 32768) return;  // the first archive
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

void QuickChatCatType::decodeField(int field, Buffer& buffer) {
    if (field == 1) {
        description = buffer.gjstr();
        return;
    }
    int count = 0;
    int i = 0;
    if (field == 2) {
        count = buffer.g1();
        subcategories = Array<int>(count);
        subcategoryShortcuts = Array<int>(count);
        for (i = 0; i < count; i++) {
            subcategories[i] = buffer.g2();
            subcategoryShortcuts[i] = unsignedByte(buffer.g1b());
        }
    } else if (field == 3) {
        count = buffer.g1();
        phrases = Array<int>(count);
        phraseShortcuts = Array<int>(count);
        for (i = 0; i < count; i++) {
            phrases[i] = buffer.g2();
            phraseShortcuts[i] = unsignedByte(buffer.g1b());
        }
    } else if (field == 4) {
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

} // namespace rt4
