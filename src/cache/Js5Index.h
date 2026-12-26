#ifndef RT4_JS5INDEX_H
#define RT4_JS5INDEX_H

#include <cstdint>

#include "core/Array.h"


namespace rt4 {

class IntHashTable;

class Js5Index : public Object {
public:
    Array<Array<int>> fileNameHashes;
    Array<int> groupChecksums;
    int size{};
    Ref<IntHashTable> groupNameHashTable;
    Array<int> groupIds;
    Array<int> groupCapacities;
    Array<int> groupNameHashes;
    Array<int> groupSizes;
    Array<int> groupVersions;
    Array<Array<int>> fileIds;
    int capacity{};
    int version{};
    Array<Ref<IntHashTable>> fileNameHashTables;
    int checksum{};

    Js5Index(Array<int8_t> data, int expectedChecksum);
    virtual ~Js5Index();

    void decode(Array<int8_t> data);
};

} // namespace rt4

#endif
