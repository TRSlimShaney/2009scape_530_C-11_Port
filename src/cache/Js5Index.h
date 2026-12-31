#ifndef RT4_JS5INDEX_H
#define RT4_JS5INDEX_H

#include <cstdint>
#include <vector>

#include "core/Array.h"
#include "core/UniqueArray.h"

namespace rt4 {

class Buffer;

// What is in an archive: its groups, and the files in each. The arrays have a place for every number up to the
// highest group's, used or not. There are some 70000 groups in all, so what follows from the rest isn't kept.
class Js5Index {
public:
    // Throws when the data has another checksum.
    Js5Index(const Array<int8_t>& data, int expectedChecksum);

    int checksum;
    int version = 0;
    int size = 0;      // how many groups there are
    int capacity = 0;  // one more than the highest number of a group

    UniqueArray<int> groupChecksums;
    UniqueArray<int> groupVersions;
    UniqueArray<uint16_t> groupSizes;  // how many files there are

    bool hasGroup(int group) const { return isUsed_.at((size_t)group); }
    int groupCapacity(int group) const {  // one more than the highest number of a file
        const ArrayView<const int> ids = fileIds(group);
        return ids.empty() ? groupSizes.at(group) : ids[ids.length() - 1] + 1;
    }

    // Names are only known by their hash. Null in an archive without names.
    UniqueArray<int> groupNameHashes;

    ArrayView<const int> fileIds(int group) const { return fileIds_.of(group, groupSizes.at(group)); }  // empty for a group that has all numbers from 0
    ArrayView<const int> fileNameHashes(int group) const { return fileNameHashes_.of(group, groupCapacity(group)); }  // empty without names
    int fileId(int group, int i) const {
        const ArrayView<const int> ids = fileIds(group);
        return ids.empty() ? i : ids[i];
    }
    void discardNames(bool groups);  // of the files, and of the groups too

private:
    std::vector<bool> isUsed_;  // by group

    // The numbers of all groups' files in one array: most groups have a single file, and none here.
    struct OfFiles {
        struct Start {
            int group, at;
        };
        std::vector<int> numbers;
        std::vector<Start> starts;  // of the groups that have some, in rising order
        void begin(int group) { starts.push_back({group, (int)numbers.size()}); }
        ArrayView<const int> of(int group, int count) const;  // empty for a group without any
    };
    OfFiles fileIds_, fileNameHashes_;

    void decode(Buffer& buffer);
};

} // namespace rt4

#endif
