// Not in the original: what the scenery of a place is made of, in one piece on a console's hard drive. A drive takes some ten
// milliseconds to get anywhere, whatever it reads there, and the parts of the scenery are all over MediaFiles.
//
// The game writes a pack the first time it makes the scenery of a place, and again when something is missing in it. Between
// begin and end, MediaFiles and Js5 take from the pack what is in it, and give it what is not.
//
// console_places.dat has the packs. console_places.idx says where they are: MAGIC, then an entry for each. When the first is
// full, both are started afresh with the next game.
#ifndef RT4_PLACEFILES_H
#define RT4_PLACEFILES_H

#include <cstdint>
#include <functional>
#include <vector>

#include "core/Array.h"
#include "core/Owned.h"

namespace rt4 {

class FileOnDisk;

class PlaceFiles {
public:
    // Of the objects in a block of 8 x 8 tiles; of those around it that they touch; and the types in a square of 64 x 64
    enum What { OBJECTS, NEIGHBORS, TYPES, WATER_TYPES };
    enum : int { FILE = 1000 };  // a kind of thing, next to those of MediaFiles: a file of an archive (its number is added)
    static const char* const DATA;
    static const char* const INDEX;
    static const int64_t MOST = INT64_C(256) << 20;

    typedef std::function<Owned<FileOnDisk>(const char* name, int64_t most)> Open;

    PlaceFiles();
    ~PlaceFiles();

    void open(const Open& file, int64_t most = MOST);
    void close();
    bool isOpen() const { return data_ != nullptr; }

    void begin(What what, int tileX, int tileY);  // in tiles of the world
    void end();                                   // writes the pack if it has got anything new
    void beginWith(What what, int tileX, int tileY);  // another one after begin. Then they are only read.
    bool isActive() const { return isActive_; }
    // Whether it is known what the pack has: it is only read once something of it is needed.
    bool isRead() const { return isRead_; }
    bool isNew() { const auto found = entryOf(place_); return found == entries_.end() || found->entry.place != place_; }

    // source: a checksum of what the thing is made from
    int lengthOf(int kind, int id, int source);  // -1 if the pack hasn't got it
    Array<int8_t> read(int kind, int id, int source);
    void add(int kind, int id, int source, const Array<int8_t>& bytes);

    int written = 0, used = 0;  // packs, since they were opened
    int count() const { return (int)entries_.size(); }

private:
    static const int UNIT = 4096;  // bytes: where a pack can begin
    static const int LONGEST = 4 << 20;
    struct Entry {
        uint32_t place;
        uint32_t at, length;  // in units, and in bytes
        uint32_t check;
    };
    struct Kept {  // an entry, and where it is in the file
        Entry entry;
        int number;
    };
    struct Thing {
        int32_t kind, id, source, length;
    };
    struct Found {
        Thing thing;
        Array<int8_t> pack;
        int start;
    };
    struct Added {
        Thing thing;
        Array<int8_t> bytes;
    };

    Owned<FileOnDisk> data_, index_;
    std::vector<Kept> entries_;  // by the place

    bool isActive_ = false, isRead_ = false;
    uint32_t place_ = 0;
    std::vector<uint32_t> others_;  // after beginWith
    std::vector<Found> things_;     // of the packs
    std::vector<Added> added_;

    std::vector<Kept>::iterator entryOf(uint32_t place);
    void readIndex();
    void readPacks();
    void readPack(uint32_t place);
    int find(int kind, int id, int source);  // in things_, or -1
    void write();
};

} // namespace rt4

#endif
