#ifndef RT4_JS5INDEX_H
#define RT4_JS5INDEX_H

#include <cstdint>

#include "core/Array.h"
#include "core/IntHashTable.h"
#include "core/Owned.h"
#include "core/UniqueArray.h"

namespace rt4 {

class Buffer;

// What is in an archive: its groups, and the files in each. The arrays have a place for every number up to the
// highest group's, used or not.
class Js5Index {
public:
    // Throws when the data has another checksum.
    Js5Index(const Array<int8_t>& data, int expectedChecksum);

    int checksum;
    int version = 0;
    int size = 0;      // how many groups there are
    int capacity = 0;  // one more than the highest number of a group

    UniqueArray<int> groupIds;  // the numbers that are used
    UniqueArray<int> groupChecksums;
    UniqueArray<int> groupVersions;
    UniqueArray<int> groupSizes;       // how many files there are
    UniqueArray<int> groupCapacities;  // one more than the highest number of a file
    UniqueArray<UniqueArray<int>> fileIds;   // null for a group that has all numbers from 0

    // Names are only known by their hash. Null in an archive without names.
    UniqueArray<int> groupNameHashes;
    UniqueArray<UniqueArray<int>> fileNameHashes;
    Owned<IntHashTable> groupNameHashTable;
    UniqueArray<Owned<IntHashTable>> fileNameHashTables;

    int fileId(int group, int i) const { return fileIds[group].empty() ? i : fileIds[group][i]; }

private:
    void decode(Buffer& buffer);
};

} // namespace rt4

#endif
