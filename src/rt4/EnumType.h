#ifndef RT4_ENUMTYPE_H
#define RT4_ENUMTYPE_H

#include "jvm/jvm.h"
#include "rt4/SecondaryNode.h"

namespace rt4 {

class Buffer;
class HashTable;
class JagString;

class EnumType : public SecondaryNode {
public:
    int valueType{};
    int keyType{};
    jvm::Ref<HashTable> table;
    jvm::Ref<HashTable> inverseTable;
    int defaultInt{};
    static jvm::Ref<JagString> NULL_;
    jvm::Ref<JagString> defaultString;

    EnumType();
    virtual ~EnumType();

    void decode(int opcode, jvm::Ref<Buffer> buf);
    jvm::Ref<JagString> getString(int key);
    bool containsValue(jvm::Ref<JagString> value);
    void inverseStrings();
    int getInt(int key);
    bool containsValue(int value);
    void inverseInts();
    void decode(jvm::Ref<Buffer> buf);

    static void clinit();
};

} // namespace rt4

#endif
