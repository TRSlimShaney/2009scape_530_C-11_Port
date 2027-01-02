// Not in the original: what a console would take too long for, made ahead of the game and kept on its hard drive beside the
// game's files, as it is used: groups that are unpacked, models that are read, sounds that are decoded, textures that are
// drawn. rt4-media makes it all. What is missing, or was made from something that has changed since, the game makes as
// without these files, and keeps for the next time.
//
// console_media.dat has the things one after the other, each in one piece, so that it takes a single read. Most are packed
// (Packing).
// console_media.idx says where they are: MAGIC, then for each kind the places of its PAGES pages, then the pages, each with
// PER_PAGE entries. The numbers are in the byte order of the computer: a big-endian console, such as the Wii, needs files
// that were made for it.
#ifndef RT4_MEDIAFILES_H
#define RT4_MEDIAFILES_H

#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

#include "core/Array.h"
#include "core/Errors.h"
#include "core/Owned.h"
#include "cache/PlaceFiles.h"
#include "cache/RecentThings.h"

namespace rt4 {

class FileOnDisk;

// The numbers of the TABLEs
struct MediaTables {
    enum { RIDGES, STREAKS, PALETTE = 100,  // PALETTE + the brightness in percent
           SQUARES = 1024,                  // the list of PlaceFiles
           WHOLE = 1025 };                  // WHOLE + the archive: nothing, all of its groups were found to be there. The source is the checksum of its index
};

class MediaFiles {
public:
    enum Kind { NEAR_MODEL, FAR_MODEL, SCENERY_MODEL, MODEL, SAMPLE, EFFECT, SD_TEXTURE, HD_TEXTURE, TABLE, GROUP, DECORATION_MODEL = GROUP + 7, CHIP_SAMPLE = GROUP + 14, SOUND_GROUP = GROUP + 28, KINDS = SOUND_GROUP + 28 };  // GROUP + the archive: unpacked. SOUND_GROUP + the archive: nothing, the group on the disk was found to be sound
    // CHIP_SAMPLE: the instruments' samples for a chip that plays them by itself (SoundChip). It has the number of their archive, which needs none as such.
    static const char* const DATA;  // the names of the files
    static const char* const INDEX;

    typedef std::function<Owned<FileOnDisk>(const char* name, int64_t most)> Open;  // most: bytes; a longer file is started afresh

    MediaFiles();
    ~MediaFiles();

    PlaceFiles places;  // closed with this

    void keepMoreIf(std::function<bool(int bytes)> hasRoom) { recent_.hasRoom = std::move(hasRoom); }  // in memory, of what was read last
    void keepLess();                                                                                   // when memory is short

    // Finds what a disk has damaged, or didn't write to the end
    static uint32_t checkOf(const void* bytes, int length);
    // The same for bytes in parts, all but the last of a multiple of 4
    class Check {
        uint32_t sum_;

    public:
        explicit Check(int length) : sum_((uint32_t)length + 1) {}  // of all
        void add(const void* bytes, int length);
        uint32_t sum() const { return sum_ ^ sum_ >> 15; }
    };

    void open(const Open& file);
    void close();
    bool isOpen() const { return data_ != nullptr; }

    // source: a checksum of what it is made from. With another one it is out of date.
    bool has(int kind, int id, int source);
    Array<int8_t> read(int kind, int id, int source);  // null if there is none that is up to date and sound
    void write(int kind, int id, int source, const void* bytes, int length);
    int lengthInPlace(int kind, int id, int source);  // in the pack of the place; -1 if that hasn't got it
    // For what is too large to have in memory, a part at a time. It isn't checked for damage.
    int lengthOf(int kind, int id, int source);  // -1 if there is none
    bool readPart(int kind, int id, int source, int from, void* to, int length);

    int64_t size() const;    // bytes, of the things
    int64_t wasted() const;  // of these, what has been replaced since they were opened
    int written = 0;         // things, since they were opened

private:
    static const int PAGES = 256, PER_PAGE = 256;
    static const int UNIT = 16;  // bytes: where a thing can begin
    static const uint32_t IS_PACKED = 0x80000000;
    struct Entry {
        uint32_t at, length;  // in units, from 1 on; 0 is none. In bytes, with IS_PACKED if Packing made it smaller
        int32_t source;
        uint32_t check;
    };
    static int bytesOf(const Entry& entry) { return (int)(entry.length & ~IS_PACKED); }  // in the file

    Owned<FileOnDisk> data_, index_;
    std::vector<uint32_t> pages_;  // 0: there is none
    // The parts of pages used last. A hard drive takes some ten milliseconds to get anywhere, so an entry shouldn't take a read
    // of its own; but those that are needed are far apart, so that small parts do better than whole pages.
    static const int PER_PART = 32, KEPT_PARTS = 256;
    struct Part {
        uint32_t at;  // in the index, or 0
        uint32_t used;
    };
    std::vector<Part> parts_;
    std::vector<Entry> kept_;  // PER_PART for each
    uint32_t uses_ = 0;
    int64_t wasted_ = 0;
    RecentThings recent_{8, 24};
    static int64_t keyOf(int kind, int id) { return (int64_t)kind << 32 | (uint32_t)id; }

    bool readPages();
    uint32_t pageOf(int kind, int id) const;  // where it is, or 0
    Entry* entryOf(int kind, int id);         // in kept_; null if there is no page for it. Throws if it can't be read
    void setEntry(int kind, int id, const Entry& entry);
    Entry find(int kind, int id, int source);
};

// Puts numbers and arrays into bytes, or takes them out again. One function can do both, so that the two can't differ.
class MediaBytes {
public:
    MediaBytes() : isWriting(true) {}
    explicit MediaBytes(const Array<int8_t>& from) : isWriting(false), from_(from) {}

    const bool isWriting;
    std::vector<int8_t> bytes;  // when writing

    template <typename T> void one(T& value) { all(&value, 1); }
    template <typename T> void all(T* values, int count) {
        const size_t length = (size_t)count * sizeof(T);
        if (isWriting) {
            const int8_t* const first = reinterpret_cast<const int8_t*>(values);
            bytes.insert(bytes.end(), first, first + length);
        } else {
            std::memcpy(static_cast<void*>(values), take((int64_t)length), length);
        }
    }
    template <typename T> void all(Array<T>& values, int count) {
        if (!isWriting) values = Array<T>(count);
        if (count > 0) all(values.data(), count);
    }
    // The numbers take less room on the disk, as Small.
    template <typename Small, typename T> void allAs(Array<T>& values, int count) {
        if (isWriting) {
            for (int i = 0; i < count; i++) {
                Small value = (Small)values[i];
                one(value);
            }
            return;
        }
        values = Array<T>(count);
        const int8_t* const first = take((int64_t)count * (int64_t)sizeof(Small));
        for (int i = 0; i < count; i++) {
            Small value;
            std::memcpy(&value, first + (size_t)i * sizeof(Small), sizeof(Small));
            values[i] = value;
        }
    }

private:
    const Array<int8_t> from_;
    int at_ = 0;

    const int8_t* take(int64_t length) {
        if (length < 0 || length > from_.length() - at_) throw EndOfFile();
        const int8_t* const first = from_.data() + at_;
        at_ += (int)length;
        return first;
    }
};

} // namespace rt4

#endif
