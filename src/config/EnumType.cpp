#include "config/EnumType.h"

#include <algorithm>
#include <utility>

#include "core/Buffer.h"

namespace rt4 {

void EnumType::decodeField(int field, Buffer& buffer) {
    if (field == 1) {
        keyType = buffer.g1();
    } else if (field == 2) {
        valueType = buffer.g1();
    } else if (field == 3) {
        defaultString = buffer.gjstr();
    } else if (field == 4) {
        defaultInt = buffer.g4();
    } else if (field == 5 || field == 6) {
        const int count = buffer.g2();
        for (int i = 0; i < count; i++) {
            // the first value for a key counts
            const int key = buffer.g4();
            if (field == 5) texts.insert(std::make_pair(key, buffer.gjstr()));
            else numbers.insert(std::make_pair(key, buffer.g4()));
        }
    }
}

int EnumType::getInt(int key) const {
    const auto entry = numbers.find(key);
    return entry == numbers.end() ? defaultInt : entry->second;
}

Text EnumType::getString(int key) const {
    const auto entry = texts.find(key);
    return entry == texts.end() ? defaultString : entry->second;
}

bool EnumType::containsValue(int value) const {
    return std::any_of(numbers.begin(), numbers.end(),
                       [value](const std::pair<const int, int>& entry) { return entry.second == value; });
}

bool EnumType::containsValue(const Text& value) const {
    return std::any_of(texts.begin(), texts.end(),
                       [&value](const std::pair<const int, Text>& entry) { return entry.second == value; });
}

} // namespace rt4
