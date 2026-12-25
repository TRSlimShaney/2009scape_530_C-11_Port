#ifndef RT4_SECONDARYHASHTABLE_H
#define RT4_SECONDARYHASHTABLE_H

#include "jvm/jvm.h"

namespace rt4 {

class SecondaryNode;

class SecondaryHashTable : public jvm::JObject {
public:
    jvm::JArray<jvm::Ref<SecondaryNode> > buckets;

    explicit SecondaryHashTable(int size);
    virtual ~SecondaryHashTable();

};

} // namespace rt4

#endif
