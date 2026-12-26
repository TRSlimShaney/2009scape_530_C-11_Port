#ifndef RT4_CACHE_H
#define RT4_CACHE_H

#include <cstdint>

#include "core/Array.h"


namespace rt4 {

class FileOnDisk;

// One archive of the game's cache on disk: numbered groups of bytes.
//
// All archives share one data file, made of sectors of 520 bytes: 8 that say whose it is (group,
// how manieth part of it, next sector, archive) and 512 of the group. The archive's own index file
// has 6 bytes for each group: its length and first sector, 3 bytes each.
class Cache {
public:
    Cache(int archive, Borrowed<FileOnDisk> data, Borrowed<FileOnDisk> index, int maxLength);
    ~Cache();

    Array<int8_t> read(int group);  // null if it isn't there, or damaged
    bool write(int group, const Array<int8_t>& bytes);

private:
    struct Sector;
    struct Place;

    bool isSector(int sector) const;  // whether the data file has one of that number
    int newSector() const;            // the first one past its end
    Place findPlace(int group);
    Sector readHeader(int sector, int group, int part, uint8_t* bytes, int length);
    bool write(int group, const Array<int8_t>& bytes, bool overwrite);

    const int archive_;
    const Borrowed<FileOnDisk> data_;
    const Borrowed<FileOnDisk> index_;
    const int maxLength_;
};

} // namespace rt4

#endif
