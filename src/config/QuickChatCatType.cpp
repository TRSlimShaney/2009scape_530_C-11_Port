#include "config/QuickChatCatType.h"

#include "config/QuickChatPhraseTypeList.h"
#include "core/Buffer.h"

namespace rt4 {

namespace {

int findShortcut(ArrayView<const int> entries, ArrayView<const int> shortcuts, int shortcut) {
    for (int i = 0; !entries.empty() && i < entries.length(); i++) {
        if (shortcuts[i] == shortcut) return entries[i];
    }
    return -1;
}

void readEntries(Buffer& buffer, UniqueArray<int>& entries, UniqueArray<int>& shortcuts) {
    const int count = buffer.g1();
    entries = UniqueArray<int>(count);
    shortcuts = UniqueArray<int>(count);
    for (int i = 0; i < count; i++) {
        entries[i] = buffer.g2();
        shortcuts[i] = buffer.g1();
    }
}

} // namespace

void QuickChatCatType::postDecode() {
    QuickChatPhraseTypeList::toArchiveOf(id, phrases);
    QuickChatPhraseTypeList::toArchiveOf(id, subcategories);
}

int QuickChatCatType::getPhraseByShortcut(int shortcut) const { return findShortcut(phrases, phraseShortcuts, shortcut); }
int QuickChatCatType::getSubcategoryByShortcut(int shortcut) const { return findShortcut(subcategories, subcategoryShortcuts, shortcut); }

void QuickChatCatType::decodeField(int field, Buffer& buffer) {
    if (field == 1) description = buffer.gjstr();
    else if (field == 2) readEntries(buffer, subcategories, subcategoryShortcuts);
    else if (field == 3) readEntries(buffer, phrases, phraseShortcuts);
}

} // namespace rt4
