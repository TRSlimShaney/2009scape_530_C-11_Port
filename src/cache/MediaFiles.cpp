#include "cache/MediaFiles.h"

#include <algorithm>
#include <mutex>

#include "cache/FileOnDisk.h"
#include "cache/Packing.h"

namespace rt4 {

const char* const MediaFiles::DATA = "console_media.dat";
const char* const MediaFiles::INDEX = "console_media.idx";

namespace {

// How each kind is made and kept. Another number for every change there: then what is on the disk is out of date.
int formatOf(int kind) {
    typedef MediaFiles M;
    switch (kind) {
        case M::NEAR_MODEL: case M::FAR_MODEL: case M::SCENERY_MODEL: case M::DECORATION_MODEL: return 1;  // see also SimpleModel.cpp
        case M::SAMPLE: return 2;  // packed (PackedSamples)
        default: return 1;
    }
}

const uint32_t MAGIC = 0x334D5452;  // RTM3
const int64_t MOST = INT64_C(2) << 30;
const int LONGEST = 64 << 20;

// Of the world maps a part is read at a time, which can't be done if they are packed.
bool isReadInParts(int kind) { return kind == MediaFiles::GROUP + 23; }

int stamp(int kind, int source) { return (int)((uint32_t)source ^ (uint32_t)formatOf(kind) * 0x9E3779B1u); }

} // namespace

// Four bytes at a time: a CRC would take longer than the reading.
uint32_t MediaFiles::checkOf(const void* bytes, int length) {
    Check check(length);
    check.add(bytes, length);
    return check.sum();
}

void MediaFiles::Check::add(const void* bytes, int length) {
    const uint8_t* at = static_cast<const uint8_t*>(bytes);
    uint32_t sum = sum_;
    for (; length >= 4; length -= 4, at += 4) {
        uint32_t word;
        std::memcpy(&word, at, 4);
        sum = ((sum << 5 | sum >> 27) ^ word) * 0x9E3779B1u;
    }
    for (; length > 0; length--, at++) sum = ((sum << 5 | sum >> 27) ^ *at) * 0x9E3779B1u;
    sum_ = sum;
}

MediaFiles::MediaFiles() {
    places.readList = [this](int source) { return read(TABLE, MediaTables::SQUARES, source); };
    places.writeList = [this](int source, const Array<int8_t>& bytes) { write(TABLE, MediaTables::SQUARES, source, bytes.data(), bytes.length()); };
}
MediaFiles::~MediaFiles() = default;

void MediaFiles::open(const Open& file) {
    data_ = file(DATA, MOST);
    index_ = file(INDEX, MOST);
    wasted_ = 0;
    written = 0;
    parts_.assign((size_t)KEPT_PARTS, Part());
    kept_.assign((size_t)KEPT_PARTS * PER_PART, Entry());
    pages_.assign((size_t)(KINDS * PAGES), 0);
    if (data_->length() > 0 && readPages()) return;
    if (data_->length() > 0 || index_->length() > 0) {  // not ours, or from another version: both afresh
        close();
        file(DATA, 1)->close();
        file(INDEX, 1)->close();
        data_ = file(DATA, MOST);
        index_ = file(INDEX, MOST);
    }
    pages_.assign((size_t)(KINDS * PAGES), 0);
    index_->write(0, &MAGIC, 4);
    index_->write(4, pages_.data(), (int)pages_.size() * 4);
    const uint8_t nothing[UNIT] = {};  // the first unit is never a thing's
    data_->write(0, nothing, UNIT);
}

bool MediaFiles::readPages() {
    try {
        uint32_t magic = 0;
        index_->readFully(0, &magic, 4);
        if (magic != MAGIC) return false;
        index_->readFully(4, pages_.data(), (int)pages_.size() * 4);
        return true;
    } catch (const IoError&) {
        return false;
    }
}

void MediaFiles::close() {
    places.close();
    for (Owned<FileOnDisk>* const file : {&data_, &index_}) {
        if (*file != nullptr) (*file)->close();
        *file = nullptr;
    }
}

int64_t MediaFiles::size() const { return data_->length(); }
int64_t MediaFiles::wasted() const { return wasted_; }

uint32_t MediaFiles::pageOf(int kind, int id) const {
    if (kind < 0 || kind >= KINDS || id < 0 || id >= PAGES * PER_PAGE) return 0;
    return pages_[(size_t)(kind * PAGES + id / PER_PAGE)];
}

MediaFiles::Entry* MediaFiles::entryOf(int kind, int id) {
    const uint32_t page = pageOf(kind, id);
    if (page == 0) return nullptr;
    const uint32_t at = page + (uint32_t)(id % PER_PAGE / PER_PART * PER_PART) * (uint32_t)sizeof(Entry);
    Part* part = &parts_[0];
    for (Part& each : parts_) {
        if (each.at == at) {
            part = &each;
            break;
        }
        if (each.used < part->used) part = &each;
    }
    Entry* const entries = &kept_[(size_t)(part - parts_.data()) * PER_PART];
    if (part->at != at) {
        part->at = 0;
        index_->readFully(at, entries, PER_PART * (int)sizeof(Entry));
        part->at = at;
    }
    part->used = ++uses_;
    return &entries[id % PER_PART];
}

void MediaFiles::setEntry(int kind, int id, const Entry& entry) {
    index_->write((int64_t)pageOf(kind, id) + id % PER_PAGE * (int64_t)sizeof entry, &entry, (int)sizeof entry);
    *entryOf(kind, id) = entry;
}

MediaFiles::Entry MediaFiles::find(int kind, int id, int source) {
    try {
        const Entry* const found = entryOf(kind, id);
        if (found == nullptr) return Entry();
        const Entry entry = *found;
        const bool isRight = entry.at != 0 && entry.source == stamp(kind, source) && bytesOf(entry) <= LONGEST && (int64_t)entry.at * UNIT + bytesOf(entry) <= data_->length();
        return isRight ? entry : Entry();
    } catch (const IoError&) {
        return Entry();
    }
}

bool MediaFiles::has(int kind, int id, int source) {
    if (!isOpen()) return false;
    std::lock_guard<std::mutex> lock(data_->mutex);
    return recent_.has(keyOf(kind, id), stamp(kind, source)) || find(kind, id, source).at != 0;
}

Array<int8_t> MediaFiles::read(int kind, int id, int source) {
    if (!isOpen()) return nullptr;
    const bool isByPlace = (kind == MODEL || kind == SCENERY_MODEL || kind == DECORATION_MODEL) && places.isActive();
    if (isByPlace) {
        const Array<int8_t> bytes = places.read(kind, id, stamp(kind, source));
        if (bytes != nullptr) return bytes;
    }
    std::lock_guard<std::mutex> lock(data_->mutex);
    bool isPacked = false;
    Array<int8_t> bytes = recent_.get(keyOf(kind, id), stamp(kind, source), isPacked);
    if (bytes != nullptr) {
        if (isPacked) bytes = Packing::unpack(bytes.data(), bytes.length(), LONGEST);
        if (bytes != nullptr && isByPlace) places.add(kind, id, stamp(kind, source), bytes);
        return bytes;
    }
    const Entry entry = find(kind, id, source);
    if (entry.at == 0) return nullptr;
    bytes = Array<int8_t>(bytesOf(entry));
    try {
        if (bytes.length() > 0) data_->readFully((int64_t)entry.at * UNIT, bytes.data(), bytes.length());
    } catch (const IoError&) {
        return nullptr;
    }
    bool isSound = checkOf(bytes.data(), bytes.length()) == entry.check;
    if (isSound && bytes.length() <= RecentThings::LONGEST) recent_.put(keyOf(kind, id), stamp(kind, source), (entry.length & IS_PACKED) != 0, bytes);
    if (isSound && (entry.length & IS_PACKED) != 0) {
        bytes = Packing::unpack(bytes.data(), bytes.length(), LONGEST);
        isSound = bytes != nullptr;
    }
    if (isSound) {
        if (isByPlace) places.add(kind, id, stamp(kind, source), bytes);
        return bytes;
    }
    // It is made again, and until then not looked for here.
    try {
        setEntry(kind, id, Entry());
    } catch (const IoError&) {
    }
    return nullptr;
}

void MediaFiles::keepLess() {
    if (!isOpen()) return;
    std::lock_guard<std::mutex> lock(data_->mutex);
    recent_.giveBack();
}

int MediaFiles::lengthInPlace(int kind, int id, int source) { return places.lengthOf(kind, id, stamp(kind, source)); }

int MediaFiles::lengthOf(int kind, int id, int source) {
    if (!isOpen()) return -1;
    std::lock_guard<std::mutex> lock(data_->mutex);
    const Entry entry = find(kind, id, source);
    return entry.at == 0 || (entry.length & IS_PACKED) != 0 ? -1 : (int)entry.length;
}

bool MediaFiles::readPart(int kind, int id, int source, int from, void* to, int length) {
    if (!isOpen()) return false;
    std::lock_guard<std::mutex> lock(data_->mutex);
    const Entry entry = find(kind, id, source);
    if (entry.at == 0 || (entry.length & IS_PACKED) != 0 || from < 0 || length < 0 || (int64_t)from + length > entry.length) return false;
    try {
        if (length > 0) data_->readFully((int64_t)entry.at * UNIT + from, to, length);
        return true;
    } catch (const IoError&) {
        return false;
    }
}

void MediaFiles::write(int kind, int id, int source, const void* bytes, int length) {
    if (!isOpen() || length > LONGEST || kind < 0 || kind >= KINDS || id < 0 || id >= PAGES * PER_PAGE) return;
    uint32_t flag = 0;
    const std::vector<int8_t> packed = isReadInParts(kind) ? std::vector<int8_t>() : Packing::pack(bytes, length);
    if (!packed.empty()) {
        bytes = packed.data();
        length = (int)packed.size();
        flag = IS_PACKED;
    }
    std::lock_guard<std::mutex> lock(data_->mutex);
    recent_.remove(keyOf(kind, id));
    try {
        if (pageOf(kind, id) == 0) {
            const std::vector<Entry> empty((size_t)PER_PAGE);
            const uint32_t page = (uint32_t)index_->length();
            index_->write(page, empty.data(), PER_PAGE * (int)sizeof(Entry));
            const size_t which = (size_t)(kind * PAGES + id / PER_PAGE);
            index_->write(4 + (int64_t)which * 4, &page, 4);
            pages_[which] = page;
        }
        const Entry before = *entryOf(kind, id);
        const int64_t at = (data_->length() + UNIT - 1) / UNIT * UNIT;
        // The thing first: if the power goes, there is no entry for half of one.
        const Entry entry = {(uint32_t)(at / UNIT), (uint32_t)length | flag, stamp(kind, source), checkOf(bytes, length)};
        if (length > 0) data_->write(at, bytes, length);
        setEntry(kind, id, entry);
        if (before.at != 0) wasted_ += bytesOf(before);
        written++;
    } catch (const IoError&) {  // the disk is full: it works without
    }
}

} // namespace rt4
