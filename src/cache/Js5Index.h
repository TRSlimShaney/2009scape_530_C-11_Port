#ifndef RT4_JS5INDEX_H
#define RT4_JS5INDEX_H

#include <cstdint>
#include <vector>

#include "core/Array.h"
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

    // Names are only known by their hash. Null in an archive without names.
    UniqueArray<int> groupNameHashes;

    ArrayView<const int> fileIds(int group) const { return fileIds_.of(group, groupSizes.at(group)); }  // empty for a group that has all numbers from 0
    ArrayView<const int> fileNameHashes(int group) const { return fileNameHashes_.of(group, groupCapacities.at(group)); }  // empty without names
    int fileId(int group, int i) const {
        const ArrayView<const int> ids = fileIds(group);
        return ids.empty() ? i : ids[i];
    }
    void discardNames(bool groups);  // of the files, and of the groups too

private:
    // The numbers of all groups' files in one array: there can be 50000 groups, most with a single file.
    struct OfFiles {
        std::vector<int> numbers;
        UniqueArray<int> starts;  // by group; -1 for a group without any
        ArrayView<const int> of(int group, int count) const {
            return starts.empty() || starts.at(group) == -1 ? ArrayView<const int>() : ArrayView<const int>(numbers.data() + starts[group], count);
        }
    };
    OfFiles fileIds_, fileNameHashes_;

    void decode(Buffer& buffer);
};

} // namespace rt4

#endif
