#include "config/ParamTable.h"

#include "core/Buffer.h"

namespace rt4 {

void ParamTable::decode(Buffer& buffer) {
    const int count = buffer.g1();
    entries_.reserve(entries_.size() + (size_t)count);
    for (int i = 0; i < count; i++) {
        Entry entry = Entry();
        entry.isText = buffer.g1() == 1;
        entry.key = buffer.g3();
        if (entry.isText) {
            entry.text = buffer.gjstr();
        } else {
            entry.number = buffer.g4();
        }
        entries_.push_back(entry);
    }
}

const ParamTable::Entry* ParamTable::find(int key) const {
    for (const Entry& entry : entries_) {
        if (entry.key == key) return &entry;
    }
    return nullptr;
}

int ParamTable::getInt(int key, int defaultValue) const {
    const Entry* entry = find(key);
    return entry == nullptr || entry->isText ? defaultValue : entry->number;
}

Text ParamTable::getText(int key, const Text& defaultValue) const {
    const Entry* entry = find(key);
    return entry == nullptr || !entry->isText ? defaultValue : entry->text;
}

} // namespace rt4
