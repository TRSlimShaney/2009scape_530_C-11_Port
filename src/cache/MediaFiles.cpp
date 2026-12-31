#include "cache/MediaFiles.h"

#include <algorithm>
#include <mutex>

#include "cache/FileOnDisk.h"

namespace rt4 {

const char* const MediaFiles::DATA = "console_media.dat";
const char* const MediaFiles::INDEX = "console_media.idx";

namespace {

// How each kind is made and kept. Another number for every change there: then what is on the disk is out of date.
int formatOf(int kind) {
    typedef MediaFiles M;
    switch (kind) {
        case M::NEAR_MODEL: case M::FAR_MODEL: case M::SCENERY_MODEL: return 1;  // see also SimpleModel.cpp
        default: return 1;
    }
}

const uint32_t MAGIC = 0x324D5452;  // RTM2
const int64_t MOST = INT64_C(2) << 30;
const int LONGEST = 64 << 20;

int stamp(int kind, int source) { return (int)((uint32_t)source ^ (uint32_t)formatOf(kind) * 0x9E3779B1u); }

} // namespace

// Four bytes at a time: a CRC would take longer than the reading.
uint32_t MediaFiles::checkOf(const void* bytes, int length) {
    const uint8_t* at = static_cast<const uint8_t*>(bytes);
    uint32_t sum = (uint32_t)length + 1;
    for (; length >= 4; length -= 4, at += 4) {
        uint32_t word;
        std::memcpy(&word, at, 4);
        sum = ((sum << 5 | sum >> 27) ^ word) * 0x9E3779B1u;
    }
    for (; length > 0; length--, at++) sum = ((sum << 5 | sum >> 27) ^ *at) * 0x9E3779B1u;
    return sum ^ sum >> 15;
}

MediaFiles::MediaFiles() = default;
MediaFiles::~MediaFiles() = default;

void MediaFiles::open(const Open& file) {
    data_ = file(DATA, MOST);
    index_ = file(INDEX, MOST);
    wasted_ = 0;
    written = 0;
    for (Page& page : kept_) page = Page();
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
    const uint32_t at = pageOf(kind, id);
    if (at == 0) return nullptr;
    Page* page = &kept_[0];
    for (Page& each : kept_) {
        if (each.at == at) {
            page = &each;
            break;
        }
        if (each.used < page->used) page = &each;
    }
    if (page->at != at) {
        page->at = 0;
        page->entries.resize((size_t)PER_PAGE);
        index_->readFully(at, page->entries.data(), PER_PAGE * (int)sizeof(Entry));
        page->at = at;
    }
    page->used = ++uses_;
    return &page->entries[(size_t)(id % PER_PAGE)];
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
        const bool isRight = entry.at != 0 && entry.source == stamp(kind, source) && entry.length <= (uint32_t)LONGEST && (int64_t)entry.at * UNIT + entry.length <= data_->length();
        return isRight ? entry : Entry();
    } catch (const IoError&) {
        return Entry();
    }
}

bool MediaFiles::has(int kind, int id, int source) {
    if (!isOpen()) return false;
    std::lock_guard<std::mutex> lock(data_->mutex);
    return find(kind, id, source).at != 0;
}

Array<int8_t> MediaFiles::read(int kind, int id, int source) {
    if (!isOpen()) return nullptr;
    const bool isByPlace = (kind == MODEL || kind == SCENERY_MODEL) && places.isActive();
    if (isByPlace) {
        const Array<int8_t> bytes = places.read(kind, id, stamp(kind, source));
        if (bytes != nullptr) return bytes;
    }
    std::lock_guard<std::mutex> lock(data_->mutex);
    const Entry entry = find(kind, id, source);
    if (entry.at == 0) return nullptr;
    const Array<int8_t> bytes((int)entry.length);
    try {
        if (entry.length > 0) data_->readFully((int64_t)entry.at * UNIT, bytes.data(), (int)entry.length);
    } catch (const IoError&) {
        return nullptr;
    }
    if (checkOf(bytes.data(), (int)entry.length) == entry.check) {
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

bool MediaFiles::isInPlace(int kind, int id, int source) {
    const int length = places.lengthOf(kind, id, stamp(kind, source));
    return length > 0 || (length == 0 && kind != SCENERY_MODEL);
}

int MediaFiles::lengthOf(int kind, int id, int source) {
    if (!isOpen()) return -1;
    std::lock_guard<std::mutex> lock(data_->mutex);
    const Entry entry = find(kind, id, source);
    return entry.at == 0 ? -1 : (int)entry.length;
}

bool MediaFiles::readPart(int kind, int id, int source, int from, void* to, int length) {
    if (!isOpen()) return false;
    std::lock_guard<std::mutex> lock(data_->mutex);
    const Entry entry = find(kind, id, source);
    if (entry.at == 0 || from < 0 || length < 0 || (int64_t)from + length > entry.length) return false;
    try {
        if (length > 0) data_->readFully((int64_t)entry.at * UNIT + from, to, length);
        return true;
    } catch (const IoError&) {
        return false;
    }
}

void MediaFiles::write(int kind, int id, int source, const void* bytes, int length) {
    if (!isOpen() || length > LONGEST || kind < 0 || kind >= KINDS || id < 0 || id >= PAGES * PER_PAGE) return;
    std::lock_guard<std::mutex> lock(data_->mutex);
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
        const Entry entry = {(uint32_t)(at / UNIT), (uint32_t)length, stamp(kind, source), checkOf(bytes, length)};
        if (length > 0) data_->write(at, bytes, length);
        setEntry(kind, id, entry);
        if (before.at != 0) wasted_ += before.length;
        written++;
    } catch (const IoError&) {  // the disk is full: it works without
    }
}

} // namespace rt4
