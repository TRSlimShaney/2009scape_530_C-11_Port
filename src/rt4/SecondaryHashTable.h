// rt4/SecondaryHashTable.java -> C++11. Hand-ported.
#ifndef RT4_SECONDARYHASHTABLE_H
#define RT4_SECONDARYHASHTABLE_H

#include "jvm/jvm.h"

namespace rt4 {

class SecondaryNode;

// client!rm
class SecondaryHashTable : public jvm::JObject {  // Java class
public:
    jvm::JArray<jvm::Ref<SecondaryNode> > buckets;  // client!rm.e [Lclient!rg;

    explicit SecondaryHashTable(jint size);  // client!rm.<init> (I)V
    virtual ~SecondaryHashTable();

};

} // namespace rt4

#endif
