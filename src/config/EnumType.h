#ifndef RT4_ENUMTYPE_H
#define RT4_ENUMTYPE_H

#include "jvm/jvm.h"
#include "core/SecondaryNode.h"

namespace rt4 {

class Node;
class Buffer;
template <typename T> class HashTable;
class JagString;

class EnumType : public SecondaryNode {
public:
    int valueType{};
    int keyType{};
    Ref<HashTable<Node>> table;
    Ref<HashTable<Node>> inverseTable;
    int defaultInt{};
    static Ref<JagString> NULL_;
    Ref<JagString> defaultString;

    EnumType();
    virtual ~EnumType();

    void decode(int opcode, Ref<Buffer> buf);
    Ref<JagString> getString(int key);
    bool containsValue(Ref<JagString> value);
    void inverseStrings();
    int getInt(int key);
    bool containsValue(int value);
    void inverseInts();
    void decode(Ref<Buffer> buf);

    static void clinit();
};

} // namespace rt4

#endif
