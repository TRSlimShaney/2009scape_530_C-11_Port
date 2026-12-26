#ifndef RT4_JS5_H
#define RT4_JS5_H

#include <cstdint>
#include <vector>

#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Text.h"

namespace rt4 {

class Js5Index;
class Js5ResourceProvider;

// An archive of the cache: numbered groups of numbered files. Some archives have names for them, too.
//
// Nothing here waits. What hasn't come yet is asked for, and null or false until it is there; so are
// groups and files that don't exist.
class Js5 : public Object {
public:
    // Packed groups can be forgotten once they are unpacked, and files once they are fetched.
    Js5(const Ref<Js5ResourceProvider>& provider, bool discardPacked, bool discardUnpacked);
    ~Js5();

    bool isIndexReady();
    int getChecksum();  // throws without the index
    int capacity();     // one more than the highest number of a group; -1 without the index
    int getGroupCapacity(int group);
    UniqueArray<int> getFileIds(int group);
    int getGroupId(const Text& group);  // -1 when there is none
    void discardNames(bool groups);     // of the files, and of the groups too

    bool isGroupReady(int group);
    bool isGroupReady(const Text& group) { return isGroupReady(getGroupId(group)); }
    bool isFileReady(int group, int file);
    bool isFileReady(const Text& group, const Text& file);
    bool isFileReady(int id);
    void prefetchGroup(int group);
    void prefetchGroup(const Text& group) { prefetchGroup(getGroupId(group)); }
    bool fetchAll();  // whether all groups are there
    int getPercentageComplete();
    int getPercentageComplete(int group);
    int getPercentageComplete(const Text& group) { return getPercentageComplete(getGroupId(group)); }

    Array<int8_t> fetchFile(int group, int file, ArrayView<const int> key = {});  // a key for groups that are encrypted
    Array<int8_t> fetchFile(const Text& group, const Text& file);
    Array<int8_t> fetchFile(int id);  // for archives with one file in each group, or with only one group
    Array<int8_t> peekFile(int group, int file);  // stays unpacked in any case

    void discardUnpacked(int group);
    void discardUnpacked();

private:
    bool isGroupValid(int group);
    bool isFileValid(int group, int file);
    int getFileId(int group, const Text& file) const;
    void fetchGroup(int group);
    bool isUnpacked(int group, int file) const;
    bool makeUnpacked(int group, int file, ArrayView<const int> key);
    bool unpack(int group, ArrayView<const int> key);
    Array<int8_t> uncompress(int group, ArrayView<const int> key) const;

    const Ref<Js5ResourceProvider> provider_;
    const bool discardPacked_;
    const bool discardUnpacked_;
    Ref<Js5Index> index_;
    std::vector<Array<int8_t>> packed_;                 // by group
    std::vector<std::vector<Array<int8_t>>> unpacked_;  // by group and file; no files for a group that isn't unpacked
};

} // namespace rt4

#endif
