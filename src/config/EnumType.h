#ifndef RT4_ENUMTYPE_H
#define RT4_ENUMTYPE_H

#include "core/Text.h"
#include "jvm/jvm.h"
#include "config/ConfigType.h"

namespace rt4 {

class Node;
class Buffer;
template <typename T> class HashTable;

class EnumType : public ConfigType {
public:
    int valueType{};
    int keyType{};
    Ref<HashTable<Node>> table;
    Ref<HashTable<Node>> inverseTable;
    int defaultInt{};
    Text defaultString;

    EnumType();
    virtual ~EnumType();

    Text getString(int key);
    bool containsValue(Text value);
    void inverseStrings();
    int getInt(int key);
    bool containsValue(int value);
    void inverseInts();

protected:
    void decodeField(int field, Buffer& buffer) override;
};

} // namespace rt4

#endif
