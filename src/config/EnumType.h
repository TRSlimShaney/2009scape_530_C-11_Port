#ifndef RT4_ENUMTYPE_H
#define RT4_ENUMTYPE_H

#include "core/Text.h"
#include "jvm/jvm.h"
#include "core/SecondaryNode.h"

namespace rt4 {

class Node;
class Buffer;
template <typename T> class HashTable;

class EnumType : public SecondaryNode {
public:
    int valueType{};
    int keyType{};
    Ref<HashTable<Node>> table;
    Ref<HashTable<Node>> inverseTable;
    int defaultInt{};
    Text defaultString;

    EnumType();
    virtual ~EnumType();

    void decode(int opcode, Ref<Buffer> buf);
    Text getString(int key);
    bool containsValue(Text value);
    void inverseStrings();
    int getInt(int key);
    bool containsValue(int value);
    void inverseInts();
    void decode(Ref<Buffer> buf);
};

} // namespace rt4

#endif
