#include "cache/PlaceFiles.h"

#include <algorithm>
#include <cstring>

#include "cache/FileOnDisk.h"
#include "cache/MediaFiles.h"
#include "core/Arrays.h"
#include "core/Errors.h"

namespace rt4 {

const char* const PlaceFiles::DATA = "console_places.dat";
const char* const PlaceFiles::INDEX = "console_places.idx";

namespace {

const uint32_t MAGIC = 0x31505452;  // RTP1

} // namespace

PlaceFiles::PlaceFiles() = default;
PlaceFiles::~PlaceFiles() = default;

void PlaceFiles::open(const Open& file, int64_t most) {
    entries_.clear();
    written = used = 0;
    data_ = file(DATA, most);
    index_ = file(INDEX, most);
    readIndex();
    if (!entries_.empty()) return;
    // There is none, or it is from another version, or the packs were full: both afresh
    close();
    file(DATA, 1)->close();
    file(INDEX, 1)->close();
    data_ = file(DATA, most);
    index_ = file(INDEX, most);
    index_->write(0, &MAGIC, 4);
}

void PlaceFiles::close() {
    for (Owned<FileOnDisk>* const file : {&data_, &index_}) {
        if (*file != nullptr) (*file)->close();
        *file = nullptr;
    }
    isActive_ = false;
}

void PlaceFiles::readIndex() {
    try {
        uint32_t magic = 0;
        if (index_->length() < 4) return;
        index_->readFully(0, &magic, 4);
        if (magic != MAGIC) return;
        std::vector<Entry> all((size_t)((index_->length() - 4) / (int64_t)sizeof(Entry)));
        if (!all.empty()) index_->readFully(4, all.data(), (int)(all.size() * sizeof(Entry)));
        entries_.reserve(all.size());
        for (size_t i = 0; i < all.size(); i++) {
            const Entry& entry = all[i];
            // The numbers have to stay those in the file. A pack that can't be right is made again.
            const bool isRight = entry.length <= (uint32_t)LONGEST && (int64_t)entry.at * UNIT + entry.length <= data_->length();
            entries_.push_back({isRight ? entry : Entry{entry.place, 0, 0, 0}, (int)i});
        }
        std::sort(entries_.begin(), entries_.end(), [](const Kept& a, const Kept& b) { return a.entry.place < b.entry.place; });
        if (data_->length() == 0) entries_.clear();
    } catch (const IoError&) {
        entries_.clear();
    }
}

std::vector<PlaceFiles::Kept>::iterator PlaceFiles::entryOf(uint32_t place) {
    return std::lower_bound(entries_.begin(), entries_.end(), place, [](const Kept& each, uint32_t wanted) { return each.entry.place < wanted; });
}

namespace {

uint32_t numberOf(PlaceFiles::What what, int tileX, int tileY) { return (uint32_t)what << 28 | (uint32_t)(tileX >> 3 & 0x3FFF) << 14 | (uint32_t)(tileY >> 3 & 0x3FFF); }

} // namespace

void PlaceFiles::begin(What what, int tileX, int tileY) {
    if (isActive_) end();
    isActive_ = isOpen();
    isRead_ = false;
    place_ = numberOf(what, tileX, tileY);
}

void PlaceFiles::beginWith(What what, int tileX, int tileY) { if (isActive_) others_.push_back(numberOf(what, tileX, tileY)); }

void PlaceFiles::readPacks() {
    isRead_ = true;
    readPack(place_);
    for (const uint32_t other : others_) readPack(other);
}

void PlaceFiles::readPack(uint32_t place) {
    const auto found = entryOf(place);
    if (found == entries_.end() || found->entry.place != place || found->entry.length < 4) return;
    const Entry& entry = found->entry;
    const size_t before = things_.size();
    try {
        const Array<int8_t> bytes((int)entry.length);
        data_->readFully((int64_t)entry.at * UNIT, bytes.data(), (int)entry.length);
        if (MediaFiles::checkOf(bytes.data(), bytes.length()) != entry.check) return;
        MediaBytes from(bytes);
        int32_t count = 0;
        from.one(count);
        int start = 4 + count * (int)sizeof(Thing);
        for (int i = 0; i < count; i++) {
            Thing thing;
            from.one(thing);
            things_.push_back({thing, bytes, start});
            start += thing.length;
        }
        used++;
    } catch (const Error&) {
        things_.resize(before);
    }
}

int PlaceFiles::find(int kind, int id, int source) {
    if (!isRead_) readPacks();
    for (size_t i = 0; i < things_.size(); i++) {
        const Thing& thing = things_[i].thing;
        if (thing.id == id && thing.kind == kind && thing.source == source) return (int)i;
    }
    return -1;
}

int PlaceFiles::lengthOf(int kind, int id, int source) {
    const int found = find(kind, id, source);
    if (found != -1) return things_[(size_t)found].thing.length;
    for (const Added& added : added_) if (added.thing.id == id && added.thing.kind == kind && added.thing.source == source) return added.thing.length;
    return -1;
}

Array<int8_t> PlaceFiles::read(int kind, int id, int source) {
    const int found = find(kind, id, source);
    if (found != -1) {
        const Found& it = things_[(size_t)found];
        const Array<int8_t> bytes(it.thing.length);
        if (it.thing.length > 0) copyElements(it.pack, it.start, bytes, 0, it.thing.length);
        return bytes;
    }
    for (const Added& added : added_) if (added.thing.id == id && added.thing.kind == kind && added.thing.source == source) return added.bytes;
    return nullptr;
}

void PlaceFiles::add(int kind, int id, int source, const Array<int8_t>& bytes) {
    if (isActive_ && others_.empty() && lengthOf(kind, id, source) == -1) added_.push_back({{kind, id, source, bytes.length()}, bytes});
}

void PlaceFiles::end() {
    if (isActive_ && !added_.empty()) write();
    isActive_ = false;
    others_.clear();
    things_.clear();
    added_.clear();
}

void PlaceFiles::write() {
    // Without what has become out of date
    const auto isReplaced = [this](const Thing& old) {
        return std::any_of(added_.begin(), added_.end(), [&](const Added& added) { return added.thing.kind == old.kind && added.thing.id == old.id; });
    };
    std::vector<Thing> things;
    int64_t length = 4;
    for (const Found& old : things_) if (!isReplaced(old.thing)) things.push_back(old.thing);
    for (const Added& added : added_) things.push_back(added.thing);
    for (const Thing& thing : things) length += (int64_t)sizeof(Thing) + thing.length;
    if (length > LONGEST) return;

    MediaBytes out;
    out.bytes.reserve((size_t)length);
    int32_t count = (int32_t)things.size();
    out.one(count);
    out.all(things.data(), count);
    for (const Found& old : things_) if (!isReplaced(old.thing)) out.all(old.pack.data() + old.start, old.thing.length);
    for (const Added& added : added_) if (added.bytes.length() > 0) out.all(added.bytes.data(), added.bytes.length());

    const auto units = [](int64_t bytes) { return (bytes + UNIT - 1) / UNIT; };
    try {
        auto found = entryOf(place_);
        const bool isNew = found == entries_.end() || found->entry.place != place_;
        const bool fits = !isNew && found->entry.length > 0 && units(length) <= units(found->entry.length);
        const Entry entry = {place_, fits ? found->entry.at : (uint32_t)units(data_->length()), (uint32_t)length, MediaFiles::checkOf(out.bytes.data(), (int)length)};
        data_->write((int64_t)entry.at * UNIT, out.bytes.data(), (int)length);
        const int number = isNew ? (int)entries_.size() : found->number;
        index_->write(4 + number * (int64_t)sizeof(Entry), &entry, (int)sizeof(Entry));
        if (isNew) entries_.insert(found, {entry, number});
        else found->entry = entry;
        written++;
    } catch (const IoError&) {  // the disk or the file is full: it works without
    }
}

} // namespace rt4
