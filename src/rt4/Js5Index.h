#ifndef RT4_JS5INDEX_H
#define RT4_JS5INDEX_H

#include "jvm/jvm.h"

namespace rt4 {

class IntHashTable;

class Js5Index : public jvm::JObject {
public:
    jvm::JArray<jvm::JArray<int> > fileNameHashes;
    jvm::JArray<int> groupChecksums;
    int size{};
    jvm::Ref<IntHashTable> groupNameHashTable;
    jvm::JArray<int> groupIds;
    jvm::JArray<int> groupCapacities;
    jvm::JArray<int> groupNameHashes;
    jvm::JArray<int> groupSizes;
    jvm::JArray<int> groupVersions;
    jvm::JArray<jvm::JArray<int> > fileIds;
    int capacity{};
    int version{};
    jvm::JArray<jvm::Ref<IntHashTable> > fileNameHashTables;
    int checksum{};

    Js5Index(jvm::JArray<int8_t> data, int expectedChecksum);
    virtual ~Js5Index();

    void decode(jvm::JArray<int8_t> data);
};

} // namespace rt4

#endif
