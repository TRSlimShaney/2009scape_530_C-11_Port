#ifndef RT4_ENUMTYPE_H
#define RT4_ENUMTYPE_H

#include <map>

#include "config/ConfigType.h"
#include "core/Text.h"

namespace rt4 {

// A table that scripts look things up in: numbers or texts by number.
class EnumType : public ConfigType {
public:
    enum { TEXTS = 's' };  // a valueType

    int keyType = 0;    // what the numbers stand for, as a letter
    int valueType = 0;
    int defaultInt = 0;
    Text defaultString = "null";
    std::map<int, int> numbers;
    std::map<int, Text> texts;

    int getInt(int key) const;
    Text getString(int key) const;
    bool containsValue(int value) const;
    bool containsValue(const Text& value) const;
    int size() const { return (int)(numbers.size() + texts.size()); }

protected:
    void decodeField(int field, Buffer& buffer) override;
};

} // namespace rt4

#endif
