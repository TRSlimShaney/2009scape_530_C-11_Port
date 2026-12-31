#ifndef RT4_JS5_H
#define RT4_JS5_H

#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>

#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Text.h"

namespace rt4 {

class Js5Index;
class Js5ResourceProvider;
class Js5GroupReader;
class MediaFiles;

// An archive of the cache: numbered groups of numbered files. Some archives have names for them, too.
//
// Nothing here waits. What hasn't come yet is asked for, and null or false until it is there; so are
// groups and files that don't exist.
class Js5 {
public:
    // Packed groups can be forgotten once they are unpacked, and files once they are fetched.
    // rereads, not in the original: packed groups that are on disk aren't kept at all, for want of memory.
    Js5(Borrowed<Js5ResourceProvider> provider, bool discardPacked, bool discardUnpacked, bool rereads = false);
    ~Js5();

    // Not in the original: where its groups are kept ready for use, and which archive this is there. kind: what is made of
    // a group, if that is kept instead of the group itself.
    void useMedia(MediaFiles& files, int archive, int kind);
    void useMedia(MediaFiles& files, int archive);
    void stopMedia();
    MediaFiles* media() const { return media_; }  // or null
    bool keepsFilesByPlace = false;  // whether its files are kept in the packs of places (PlaceFiles), too
    bool markSound(int group);     // for rt4-media: that the game needn't see if it is, for one that can't be unpacked
    bool prepareMedia(int group);  // for rt4-media: unpacks and keeps it. False if it isn't there

    bool isIndexReady();
    int getChecksum();  // throws without the index
    int getGroupChecksum(int group);  // not in the original. 0 if there is no such group
    int capacity();     // one more than the highest number of a group; -1 without the index
    int getGroupCapacity(int group);
    UniqueArray<int> getFileIds(int group);
    int getGroupId(const Text& group);  // -1 when there is none
    int getFileId(int group, const Text& file) const;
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

    std::unique_ptr<Js5GroupReader> readerOf(int group);  // not in the original. Null if it isn't there, or has to be unpacked whole.

    void discardUnpacked(int group);
    void discardUnpacked();

private:
    // The files of a group one after the other. Each is copied out when it is fetched: a group can have hundreds, most of
    // them smaller than what comes with an array of its own.
    struct Unpacked {
        struct Place { int start = -1, length = 0; };  // -1: there is none, or it was fetched and forgotten
        Array<int8_t> bytes;
        std::vector<Place> files;  // by their number

        Array<int8_t> file(int number) const;  // or null
        bool has(int number) const { return !files.empty() && files[(size_t)number].start != -1; }
        bool isEmpty() const;
    };

    bool isGroupValid(int group);
    bool isFileValid(int group, int file);
    void fetchGroup(int group);
    Array<int8_t> packed(int group) const;  // null if it isn't here
    bool isThere(int group) const;          // here, or on the disk to be read again
    bool isUnpacked(int group, int file) const;
    bool makeUnpacked(int group, int file, ArrayView<const int> key);
    bool unpack(int group, ArrayView<const int> key);
    bool readUnpacked(int group, Unpacked& files);
    void keepUnpacked(int group, const Unpacked& files);
    bool isInMedia(int group) const;
    Array<int8_t> uncompress(int group, ArrayView<const int> key, bool& isRight) const;

    const Borrowed<Js5ResourceProvider> provider_;
    const bool discardPacked_;
    const bool discardUnpacked_;
    const bool rereads_;
    MediaFiles* media_ = nullptr;
    int mediaKind_ = 0, archive_ = 0;
    bool keepsGroups_ = false;  // in the media files, not what is made of them
    Borrowed<Js5Index> index_;
    // By group, only those that are here
    std::unordered_map<int, Array<int8_t>> packed_;
    std::unordered_map<int, Unpacked> unpacked_;
    std::vector<int> lastUnpacked_;  // which groups, the latest at the end; only if rereads_

    void forgetOthers(int group);
};

} // namespace rt4

#endif
