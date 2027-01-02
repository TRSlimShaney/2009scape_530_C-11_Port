#include "cache/PlaceFiles.h"

#include <algorithm>
#include <cstring>
#include <new>

#include "cache/FileOnDisk.h"
#include "cache/MediaFiles.h"
#include "cache/Packing.h"
#include "core/Arrays.h"
#include "core/Errors.h"

namespace rt4 {

const char* const PlaceFiles::DATA = "console_places.dat";
const char* const PlaceFiles::INDEX = "console_places.idx";

namespace {

const uint32_t MAGIC = 0x33505452;  // RTP3

} // namespace

PlaceFiles::PlaceFiles() = default;
PlaceFiles::~PlaceFiles() = default;

void PlaceFiles::open(const Open& file, int64_t most) {
    most_ = most;
    squares_.clear();
    for (Kept& kept : kept_) kept = Kept();
    written = used = reused = readBefore = withoutRoom = 0;
    data_ = file(DATA, INT64_MAX);
    index_ = file(INDEX, INT64_MAX);
    if (readIndex()) return;
    // There is none, or it is from another version: both afresh
    close();
    file(DATA, 1)->close();
    file(INDEX, 1)->close();
    data_ = file(DATA, INT64_MAX);
    index_ = file(INDEX, INT64_MAX);
    index_->write(0, &MAGIC, 4);
}

int64_t PlaceFiles::size() const { return data_->length(); }

void PlaceFiles::close() {
    for (Owned<FileOnDisk>* const file : {&data_, &index_}) {
        if (*file != nullptr) (*file)->close();
        *file = nullptr;
    }
    isActive_ = false;
    keepSquares({});
}

bool PlaceFiles::readIndex() {
    try {
        uint32_t magic = 0;
        if (index_->length() < 4) return false;
        index_->readFully(0, &magic, 4);
        if (magic != MAGIC) return false;
        readSquares(true);
        return true;
    } catch (const IoError&) {
        squares_.clear();
        return false;
    }
}

void PlaceFiles::readSquares(bool usesList) {
    squares_.clear();
    const auto squareOf = [this](int number) {
        int32_t square;
        index_->readFully(4 + number * (int64_t)sizeof(Directory), &square, 4);
        return square;
    };
    const int count = (int)((index_->length() - 4) / (int64_t)sizeof(Directory));
    if (count == 0) return;
    const int source = count << 16 ^ squareOf(count - 1);
    Array<int8_t> list = usesList && readList ? readList(source) : Array<int8_t>();
    if (list == nullptr || list.length() != count * 4) {
        list = Array<int8_t>(count * 4);
        for (int i = 0; i < count; i++) {
            const int32_t square = squareOf(i);
            std::memcpy(list.data() + i * 4, &square, 4);
        }
        if (writeList) writeList(source, list);
    }
    for (int i = 0; i < count; i++) {
        int32_t square;
        std::memcpy(&square, list.data() + i * 4, 4);
        squares_.push_back({square, i});
    }
    std::sort(squares_.begin(), squares_.end());
}

PlaceFiles::Place PlaceFiles::placeOf(What what, int tileX, int tileY) {
    return {(tileX >> 6 & 0xFF) << 8 | (tileY >> 6 & 0xFF), what == OBJECTS ? (tileX >> 3 & 7) << 3 | (tileY >> 3 & 7) : BLOCKS + (what - TYPES)};
}

PlaceFiles::Kept* PlaceFiles::directoryOf(int32_t square) {
    Kept* oldest = &kept_[0];
    for (Kept& kept : kept_) {
        if (kept.directory.square == square) {
            kept.used = ++uses_;
            return &kept;
        }
        if (kept.used < oldest->used) oldest = &kept;
    }
    auto found = std::lower_bound(squares_.begin(), squares_.end(), std::make_pair(square, (int32_t)0));
    if (found == squares_.end() || found->first != square) return nullptr;
    *oldest = Kept();
    Directory directory;
    index_->readFully(4 + found->second * (int64_t)sizeof(Directory), &directory, (int)sizeof directory);
    if (directory.square != square) {  // the list is of another file
        readSquares(false);
        found = std::lower_bound(squares_.begin(), squares_.end(), std::make_pair(square, (int32_t)0));
        if (found == squares_.end() || found->first != square) return nullptr;
        index_->readFully(4 + found->second * (int64_t)sizeof(Directory), &directory, (int)sizeof directory);
        directory.square = square;
    }
    oldest->directory = directory;
    oldest->number = found->second;
    oldest->used = ++uses_;
    return oldest;
}

PlaceFiles::Entry PlaceFiles::entryOf(const Place& place) {
    try {
        const Kept* const kept = directoryOf(place.square);
        if (kept == nullptr) return Entry();
        const Entry entry = kept->directory.entries[place.number];
        // One that can't be right is made again.
        const bool isRight = entry.length >= 4 && entry.length <= (uint32_t)LONGEST && (int64_t)entry.at * UNIT + entry.length <= data_->length();
        return isRight ? entry : Entry();
    } catch (const IoError&) {
        return Entry();
    }
}

void PlaceFiles::setEntry(const Place& place, const Entry& entry) {
    Kept* kept = directoryOf(place.square);
    if (kept == nullptr) {
        Directory directory;
        directory.square = place.square;
        const int number = (int)squares_.size();
        index_->write(4 + number * (int64_t)sizeof(Directory), &directory, (int)sizeof directory);
        squares_.insert(std::lower_bound(squares_.begin(), squares_.end(), std::make_pair(place.square, (int32_t)0)), {place.square, number});
        kept = directoryOf(place.square);
    }
    index_->write(4 + kept->number * (int64_t)sizeof(Directory) + 4 + place.number * (int64_t)sizeof(Entry), &entry, (int)sizeof entry);
    kept->directory.entries[place.number] = entry;
}

void PlaceFiles::begin(What what, int tileX, int tileY) {
    if (isActive_ || isPaused_) end();
    isActive_ = isOpen();
    isRead_ = isPartly_ = false;
    place_ = placeOf(what, tileX, tileY);
}

void PlaceFiles::beginWith(What what, int tileX, int tileY) { if (isActive_) others_.push_back(placeOf(what, tileX, tileY)); }

void PlaceFiles::readPacks() {
    isRead_ = true;
    readPack(place_);
    for (const Place& other : others_) readPack(other);
}

void PlaceFiles::Parts::make(int length) {
    for (; length > 0; length -= PART) all.push_back(Array<int8_t>(std::min(length, +PART)));
}

int PlaceFiles::readPart(const Entry& entry, const Parts& bytes, int from, int most) {
    const Array<int8_t>& part = bytes.all[(size_t)(from / Parts::PART)];
    const int start = from % Parts::PART, length = std::min(most, part.length() - start);
    data_->readFully((int64_t)entry.at * UNIT + from, part.data() + start, length);
    return length;
}

uint32_t PlaceFiles::checkOf(const Parts& bytes) {
    MediaFiles::Check check(bytes.length());
    for (const Array<int8_t>& part : bytes.all) check.add(part.data(), part.length());
    return check.sum();
}

PlaceFiles::Parts PlaceFiles::bytesOf(const Place& place, const Entry& entry) {
    for (const KeptPack& pack : packs_) {
        if (pack.place.square != place.square || pack.place.number != place.number || pack.entry.at != entry.at || pack.entry.length != entry.length || pack.entry.check != entry.check) continue;
        reused++;
        return pack.bytes;
    }
    Parts bytes;
    int done = 0;
    if (!ahead_.bytes.empty() && ahead_.place.square == place.square && ahead_.place.number == place.number) {  // only the rest is missing
        if (ahead_.entry.at == entry.at && ahead_.entry.length == entry.length && ahead_.entry.check == entry.check) {
            bytes = ahead_.bytes;
            done = aheadDone_;
        }
        ahead_ = KeptPack();
    }
    const int length = (int)entry.length;
    if (bytes.empty()) bytes.make(length);
    while (done < length) {
        done += readPart(entry, bytes, done, length - done);
        if (onPart) onPart(done, length);
    }
    if (checkOf(bytes) != entry.check) return Parts();
    const bool isOfSquare = place.number == BLOCKS + (SQUARE - TYPES) || place.number == BLOCKS + (WATER_SQUARE - TYPES);
    if (isOfSquare && isWanted(place.square) && hasRoom && hasRoom(bytes.length())) {
        packs_.erase(std::remove_if(packs_.begin(), packs_.end(), [&](const KeptPack& old) { return old.place.square == place.square && old.place.number == place.number; }), packs_.end());
        packs_.push_back({place, entry, bytes});
    }
    return bytes;
}

void PlaceFiles::keepSquares(const std::vector<int32_t>& squares) {
    keptSquares_ = squares;
    nextSquares_.clear();
    isShort_ = false;
    dropOthers();
}

void PlaceFiles::forgetKept() {
    packs_.clear();
    ahead_ = KeptPack();
    isShort_ = true;
}

void PlaceFiles::keepNext(const std::vector<int32_t>& squares) {
    if (squares == nextSquares_) return;
    nextSquares_ = squares;
    dropOthers();
}

bool PlaceFiles::isWanted(int32_t square) const {
    return std::find(keptSquares_.begin(), keptSquares_.end(), square) != keptSquares_.end() || std::find(nextSquares_.begin(), nextSquares_.end(), square) != nextSquares_.end();
}

void PlaceFiles::dropOthers() {
    const auto isOther = [this](const KeptPack& pack) { return !isWanted(pack.place.square); };
    packs_.erase(std::remove_if(packs_.begin(), packs_.end(), isOther), packs_.end());
    if (!ahead_.bytes.empty() && isOther(ahead_)) ahead_ = KeptPack();
}

bool PlaceFiles::isKept(const Place& place) const {
    return std::any_of(packs_.begin(), packs_.end(), [&](const KeptPack& pack) { return pack.place.square == place.square && pack.place.number == place.number; });
}

void PlaceFiles::readAhead(int bytes) {
    if (!isOpen() || isActive_ || isShort_) return;
    if (ahead_.bytes.empty()) {
        for (size_t i = 0; i < nextSquares_.size(); i++) {
            const Place place = {nextSquares_[i], BLOCKS + (SQUARE - TYPES)};
            if (isKept(place)) continue;
            const Entry entry = entryOf(place);
            if (entry.length == 0) continue;
            if (!hasRoom || !hasRoom((int)entry.length)) {
                isShort_ = true;
                return;
            }
            ahead_ = {place, entry, Parts()};
            ahead_.bytes.make((int)entry.length);
            aheadDone_ = 0;
            break;
        }
        if (ahead_.bytes.empty()) return;
    }
    bool isSound = true;
    try {
        for (const int length = ahead_.bytes.length(); aheadDone_ < length; ) {
            if (bytes == 0) return;
            const int read = readPart(ahead_.entry, ahead_.bytes, aheadDone_, std::min(bytes, length - aheadDone_));
            aheadDone_ += read;
            bytes -= read;
        }
        isSound = checkOf(ahead_.bytes) == ahead_.entry.check;
    } catch (const IoError&) {
        isSound = false;
    }
    if (isSound) {
        packs_.push_back(ahead_);
        readBefore++;
    } else {  // it is made again when it is needed
        nextSquares_.erase(std::remove(nextSquares_.begin(), nextSquares_.end(), ahead_.place.square), nextSquares_.end());
        isShort_ = true;
    }
    ahead_ = KeptPack();
}

int64_t PlaceFiles::keptBytes() const {
    int64_t all = 0;
    for (const KeptPack& pack : packs_) all += pack.bytes.length();
    return all + ahead_.bytes.length();
}

void PlaceFiles::readPack(const Place& place) {
    const Entry entry = entryOf(place);
    if (entry.length == 0) return;
    const size_t before = things_.size();
    // A square's pack has up to 2 MB, in one piece. In a busy place there may only be one without what is kept of the squares.
    for (int tries = 0; tries < 2; tries++) {
        try {
            unpack(place, entry);
            return;
        } catch (const std::bad_alloc&) {
            things_.resize(before);
            forgetKept();
        } catch (const Error&) {
            things_.resize(before);
            return;
        }
    }
    isPartly_ = true;
    withoutRoom++;
}

void PlaceFiles::unpack(const Place& place, const Entry& entry) {
    const Parts parts = bytesOf(place, entry);
    if (parts.empty()) return;
    Array<int8_t> bytes;
    if (Packing::isPacked(parts.all[0].data(), parts.all[0].length())) {
        std::vector<Packing::Piece> pieces;
        for (const Array<int8_t>& part : parts.all) pieces.push_back({part.data(), part.length()});
        bytes = Packing::unpack(pieces, LONGEST);
    } else {
        bytes = Array<int8_t>(parts.length());
        int at = 0;
        for (const Array<int8_t>& part : parts.all) {
            std::copy(part.begin(), part.end(), bytes.begin() + at);
            at += part.length();
        }
    }
    if (bytes == nullptr) return;
    MediaBytes from(bytes);
    int32_t count = 0;
    from.one(count);
    int start = 4 + count * (int)sizeof(Thing);
    things_.reserve(things_.size() + (size_t)count);
    for (int i = 0; i < count; i++) {
        Thing thing;
        from.one(thing);
        things_.push_back({thing, bytes, start});
        ids_[thing.id >> 5 & 31] |= 1u << (thing.id & 31);
        start += thing.length;
    }
    used++;
}

int PlaceFiles::find(int kind, int id, int source) {
    if (!isRead_) readPacks();
    if ((ids_[id >> 5 & 31] >> (id & 31) & 1) == 0) return -1;
    const size_t count = things_.size();
    for (size_t i = 0, at = next_; i < count; i++, at++) {
        if (at >= count) at = 0;
        const Thing& thing = things_[at].thing;
        if (thing.id != id || thing.kind != kind || thing.source != source) continue;
        next_ = at + 1;
        return (int)at;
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
    if (isActive_ && !isPartly_ && others_.empty() && lengthOf(kind, id, source) == -1) added_.push_back({{kind, id, source, bytes.length()}, bytes});
}

void PlaceFiles::end() {
    if (isActive_ && !added_.empty()) write();
    isActive_ = isPaused_ = false;
    others_.clear();
    things_.clear();
    std::fill(std::begin(ids_), std::end(ids_), 0);
    added_.clear();
}

void PlaceFiles::pause() {
    isPaused_ = isActive_;
    isActive_ = false;
}

bool PlaceFiles::resume() {
    isActive_ = isPaused_;
    isPaused_ = false;
    return isActive_;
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

    std::vector<int8_t> packed = Packing::pack(out.bytes.data(), (int)length);
    if (!packed.empty()) {
        out.bytes.swap(packed);
        length = (int64_t)out.bytes.size();
    }

    const auto units = [](int64_t bytes) { return (bytes + UNIT - 1) / UNIT; };
    try {
        const Entry before = entryOf(place_);
        const bool fits = before.length > 0 && units(length) <= units(before.length);
        const Entry entry = {fits ? before.at : (uint32_t)units(data_->length()), (uint32_t)length, MediaFiles::checkOf(out.bytes.data(), (int)length)};
        if ((int64_t)entry.at * UNIT + length > most_) return;
        data_->write((int64_t)entry.at * UNIT, out.bytes.data(), (int)length);
        setEntry(place_, entry);
        written++;
    } catch (const IoError&) {  // the disk or the file is full: it works without
    }
}

} // namespace rt4
