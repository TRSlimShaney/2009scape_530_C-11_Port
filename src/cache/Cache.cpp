#include "cache/Cache.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <mutex>

#include "core/Array.h"
#include "core/Errors.h"
#include "cache/FileOnDisk.h"

namespace rt4 {

namespace {

const int HEADER = 8;
const int PAYLOAD = 512;
const int SECTOR = HEADER + PAYLOAD;
const int INDEX_ENTRY = 6;

int get2(const uint8_t* at) { return at[0] << 8 | at[1]; }
int get3(const uint8_t* at) { return at[0] << 16 | at[1] << 8 | at[2]; }

void put2(uint8_t* at, int value) {
    at[0] = (uint8_t)(value >> 8);
    at[1] = (uint8_t)value;
}

void put3(uint8_t* at, int value) {
    at[0] = (uint8_t)(value >> 16);
    put2(at + 1, value);
}

} // namespace

struct Cache::Place {
    int length;
    int sector;  // 0 if the group has none
};

struct Cache::Sector {
    bool belongs;  // to the group and part asked for
    int next;      // 0 after the last
};

Cache::Cache(int archive, Borrowed<FileOnDisk> data, Borrowed<FileOnDisk> index, int maxLength)
    : archive_(archive), data_(data), index_(index), maxLength_(maxLength) {
}

Cache::~Cache() = default;

bool Cache::isSector(int sector) const {
    return sector > 0 && sector <= data_->length() / SECTOR;
}

int Cache::newSector() const {
    return std::max(1, (int)((data_->length() + SECTOR - 1) / SECTOR));
}

Cache::Place Cache::findPlace(int group) {
    Place place = Place();
    const int64_t at = (int64_t)group * INDEX_ENTRY;
    if (index_->length() < at + INDEX_ENTRY) return place;
    uint8_t entry[INDEX_ENTRY];
    index_->readFully(at, entry, INDEX_ENTRY);
    place.length = get3(entry);
    place.sector = get3(entry + 3);
    if (!isSector(place.sector)) place.sector = 0;
    return place;
}

// Reads that much of the sector, its header first.
Cache::Sector Cache::readHeader(int sector, int group, int part, uint8_t* bytes, int length) {
    data_->readFully((int64_t)sector * SECTOR, bytes, length);
    Sector header = Sector();
    header.next = get3(bytes + 4);
    header.belongs = get2(bytes) == (group & 0xFFFF) && get2(bytes + 2) == (part & 0xFFFF) && bytes[7] == archive_ &&
                     (header.next == 0 || isSector(header.next));
    return header;
}

Array<int8_t> Cache::read(int group) {
    std::lock_guard<std::mutex> lock(data_->mutex);
    try {
        const Place place = findPlace(group);
        if (place.sector == 0 || place.length > maxLength_) return nullptr;
        Array<int8_t> result(place.length);
        uint8_t bytes[SECTOR];
        int sector = place.sector;
        for (int done = 0, part = 0; done < place.length; part++) {
            if (sector == 0) return nullptr;
            const int length = std::min(PAYLOAD, place.length - done);
            const Sector header = readHeader(sector, group, part, bytes, HEADER + length);
            if (!header.belongs) return nullptr;
            std::copy(bytes + HEADER, bytes + HEADER + length, result.data() + done);
            done += length;
            sector = header.next;
        }
        return result;
    } catch (const IoError& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return nullptr;
    }
}

bool Cache::write(int group, const Array<int8_t>& bytes) {
    if (bytes.length() > maxLength_) throw ArgumentError();
    std::lock_guard<std::mutex> lock(data_->mutex);
    // over the sectors it has if they are sound, and into new ones otherwise
    return write(group, bytes, true) || write(group, bytes, false);
}

bool Cache::write(int group, const Array<int8_t>& bytes, bool overwrite) {
    const int length = bytes.length();
    try {
        int sector = overwrite ? findPlace(group).sector : newSector();
        if (sector == 0) return false;
        uint8_t entry[INDEX_ENTRY];
        put3(entry, length);
        put3(entry + 3, sector);
        index_->write((int64_t)group * INDEX_ENTRY, entry, INDEX_ENTRY);
        for (int done = 0, part = 0; done < length; part++) {
            uint8_t sectorBytes[SECTOR];
            int next = 0;
            if (overwrite) {
                Sector header;
                try {
                    header = readHeader(sector, group, part, sectorBytes, HEADER);
                } catch (const EndOfFile&) {
                    return true;
                }
                if (!header.belongs) return false;
                next = header.next;
            }
            if (next == 0) {
                overwrite = false;
                next = newSector();
                if (next == sector) next++;
            }
            const int partLength = std::min(PAYLOAD, length - done);
            if (done + partLength == length) next = 0;
            put2(sectorBytes, group);
            put2(sectorBytes + 2, part);
            put3(sectorBytes + 4, next);
            sectorBytes[7] = (uint8_t)archive_;
            std::copy(bytes.data() + done, bytes.data() + done + partLength, sectorBytes + HEADER);
            data_->write((int64_t)sector * SECTOR, sectorBytes, HEADER + partLength);
            done += partLength;
            sector = next;
        }
        return true;
    } catch (const IoError&) {
        return false;
    }
}

} // namespace rt4
