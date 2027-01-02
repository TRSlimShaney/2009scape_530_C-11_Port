// Not in the original: what the scenery of a place is made of, in one piece on a console's hard drive. A drive takes some ten
// milliseconds to get anywhere, whatever it reads there, and the parts of the scenery are all over MediaFiles.
//
// The game writes a pack the first time it makes the scenery of a place, and again when something is missing in it. Between
// begin and end, MediaFiles and Js5 take from the pack what is in it, and give it what is not.
//
// console_places.dat has the packs. console_places.idx says where they are: MAGIC, then a directory for each square of 64 x 64
// tiles, with an entry for each of its packs. Only the directories used last are in memory: the world has a great many packs.
// rt4-media can make them all if it has the keys of the maps.
#ifndef RT4_PLACEFILES_H
#define RT4_PLACEFILES_H

#include <cstdint>
#include <functional>
#include <utility>
#include <vector>

#include "core/Array.h"
#include "core/Owned.h"

namespace rt4 {

class FileOnDisk;

class PlaceFiles {
public:
    // Of the objects in a block of 8 x 8 tiles and those around it that they touch. Of a square of 64 x 64 tiles: the types
    // alone, for the minimap, which needs those of several at once; and all that loading it takes, also for what is underwater.
    enum What { OBJECTS, TYPES, SQUARE, WATER_SQUARE };
    enum : int { FILE = 1000,    // kinds of things, next to those of MediaFiles: a file of an archive (its number is added);
                 SIZES = 2000 };  // and of a square, how large its objects are (LocModels)
    static const char* const DATA;
    static const char* const INDEX;
    static const int64_t MOST = (INT64_C(4) << 30) - 1;  // what the file systems of the consoles can have in a file. When it is full, no more are kept.

    typedef std::function<Owned<FileOnDisk>(const char* name, int64_t most)> Open;

    PlaceFiles();
    ~PlaceFiles();

    // Which square each directory is of is kept elsewhere as well (MediaFiles): there are a thousand, each with a read of its own.
    // source: another one if the list is out of date
    std::function<Array<int8_t>(int source)> readList;  // null if there is none
    std::function<void(int source, const Array<int8_t>& bytes)> writeList;

    void open(const Open& file, int64_t most = MOST);
    void close();
    bool isOpen() const { return data_ != nullptr; }

    void begin(What what, int tileX, int tileY);  // in tiles of the world
    void end();                                   // writes the pack if it has got anything new
    void beginWith(What what, int tileX, int tileY);  // another one after begin. Then they are only read.
    bool isActive() const { return isActive_; }
    // Between parts of some work with the same pack: others don't get it, and it needn't be read again. False if it is gone.
    void pause();
    bool resume();
    // Whether it is known what the pack has: it is only read once something of it is needed.
    bool isRead() const { return isRead_; }
    bool isNew() { return entryOf(place_).length == 0; }

    // source: a checksum of what the thing is made from
    int lengthOf(int kind, int id, int source);  // -1 if the pack hasn't got it
    Array<int8_t> read(int kind, int id, int source);
    void add(int kind, int id, int source, const Array<int8_t>& bytes);

    // The next map has these squares (x << 8 | y), and what was read for all of a square is kept in memory while it is on the map:
    // where the player walks on, about half of the squares stay. Only as long as hasRoom(bytes) says so.
    void keepSquares(const std::vector<int32_t>& squares);
    void forgetKept();
    // The map after that may have these, too. What isn't kept of them yet is read by readAhead, a part of so many bytes at a
    // time, so that no frame has to wait for it. After forgetKept that is over until the next keepSquares.
    void keepNext(const std::vector<int32_t>& squares);
    void readAhead(int bytes);
    int64_t keptBytes() const;
    std::function<bool(int)> hasRoom;

    std::function<void(int done, int length)> onPart;  // told of each part that has been read of a long pack; may be empty

    int written = 0, used = 0;  // packs, since they were opened
    int reused = 0;             // of these, from memory
    int readBefore = 0;         // packs that readAhead has got
    int withoutRoom = 0;        // packs that there wasn't enough memory for: what they have is read from elsewhere
    int64_t size() const;  // bytes, of the packs

private:
    bool isPaused_ = false;
    static const int UNIT = 512;  // bytes: where a pack can begin
    static const int LONGEST = 4 << 20;
    static const int BLOCKS = 64, ENTRIES = BLOCKS + 3;  // of a square; the last are those of all of it
    static const int KEPT_DIRECTORIES = 9;
    struct Place {
        int32_t square;  // x << 8 | y
        int number;      // of the entry
    };
    struct Entry {
        uint32_t at, length;  // in units, and in bytes as it is in the file, perhaps packed (Packing); 0 is none
        uint32_t check;
    };
    struct Directory {
        int32_t square = -1;
        Entry entries[ENTRIES] = {};
    };
    struct Kept {
        Directory directory;
        int number = -1;  // in the file
        int64_t used = 0;
    };
    // The bytes of a pack as they are in the file. In parts, for there is seldom room for half a megabyte in one piece.
    struct Parts {
        static const int PART = 32 << 10;
        std::vector<Array<int8_t>> all;

        bool empty() const { return all.empty(); }
        int length() const { return empty() ? 0 : ((int)all.size() - 1) * +PART + all.back().length(); }
        void make(int length);
    };
    struct KeptPack {
        Place place;
        Entry entry;
        Parts bytes;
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
    std::vector<std::pair<int32_t, int32_t>> squares_;  // and the numbers of their directories, in order
    Kept kept_[KEPT_DIRECTORIES];
    int64_t uses_ = 0;
    int64_t most_ = 0;

    bool isActive_ = false, isRead_ = false;
    bool isPartly_ = false;  // a pack isn't read for lack of memory: then nothing is added
    Place place_{-1, 0};
    std::vector<Place> others_;  // after beginWith
    std::vector<int32_t> keptSquares_, nextSquares_;
    std::vector<KeptPack> packs_;
    KeptPack ahead_;      // is being read; without bytes there is none
    int aheadDone_ = 0;   // bytes of it
    bool isShort_ = false;  // of memory, since keepSquares
    std::vector<Found> things_;     // of the packs
    uint32_t ids_[32] = {};         // a bit for each thing, by the last digits of its id: most of what isn't there needn't be looked for
    size_t next_ = 0;               // after the one that was found last: they are asked for in nearly the same order
    std::vector<Added> added_;

    static Place placeOf(What what, int tileX, int tileY);
    Kept* directoryOf(int32_t square);  // null if there is none
    Entry entryOf(const Place& place);
    void setEntry(const Place& place, const Entry& entry);
    bool readIndex();
    void readSquares(bool usesList);
    void readPacks();
    void readPack(const Place& place);
    void unpack(const Place& place, const Entry& entry);
    Parts bytesOf(const Place& place, const Entry& entry);  // none if they are damaged
    int readPart(const Entry& entry, const Parts& bytes, int from, int most);  // no farther than its part goes; returns how many
    static uint32_t checkOf(const Parts& bytes);
    bool isKept(const Place& place) const;
    bool isWanted(int32_t square) const;  // of keptSquares_ or nextSquares_
    void dropOthers();
    int find(int kind, int id, int source);  // in things_, or -1
    void write();
};

} // namespace rt4

#endif
