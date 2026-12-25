// The numbered extra values (a number or a text each) that objects, NPCs, locations and structs carry
// for the interface scripts.
#ifndef RT4_CONFIG_PARAMTABLE_H
#define RT4_CONFIG_PARAMTABLE_H

#include <vector>

#include "core/Text.h"

namespace rt4 {

class Buffer;

class ParamTable {
public:
    struct Entry {
        int key;
        bool isText;
        int number;
        Text text;
    };

    // Adds the values in the buffer. The first value given for a key is the one that counts.
    void decode(Buffer& buffer);
    int getInt(int key, int defaultValue) const;
    Text getText(int key, const Text& defaultValue) const;

    // In the order they were read.
    const std::vector<Entry>& entries() const { return entries_; }

private:
    const Entry* find(int key) const;

    std::vector<Entry> entries_;  // seldom more than a few
};

} // namespace rt4

#endif
