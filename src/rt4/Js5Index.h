#ifndef RT4_JS5INDEX_H
#define RT4_JS5INDEX_H

#include "jvm/jvm.h"

namespace rt4 {

class IntHashTable;

class Js5Index : public jvm::JObject {
public:
    JArray<JArray<int>> fileNameHashes;
    JArray<int> groupChecksums;
    int size{};
    Ref<IntHashTable> groupNameHashTable;
    JArray<int> groupIds;
    JArray<int> groupCapacities;
    JArray<int> groupNameHashes;
    JArray<int> groupSizes;
    JArray<int> groupVersions;
    JArray<JArray<int>> fileIds;
    int capacity{};
    int version{};
    JArray<Ref<IntHashTable>> fileNameHashTables;
    int checksum{};

    Js5Index(JArray<int8_t> data, int expectedChecksum);
    virtual ~Js5Index();

    void decode(JArray<int8_t> data);
};

} // namespace rt4

#endif
