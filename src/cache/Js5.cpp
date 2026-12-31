#include "cache/Js5.h"

#include <algorithm>
#include <cstdio>

#include "cache/Js5Compression.h"
#include "cache/Js5GroupReader.h"
#include "cache/Js5Index.h"
#include "cache/Js5ResourceProvider.h"
#include "core/Arrays.h"
#include "core/Buffer.h"
#include "core/Errors.h"

namespace rt4 {

namespace {

// The first place, or -1. Names are looked for seldom, and there are few.
int placeOf(ArrayView<const int> hashes, int hash) {
    const int* const found = std::find(hashes.begin(), hashes.end(), hash);
    return found == hashes.end() ? -1 : (int)(found - hashes.begin());
}

} // namespace

Js5::Js5(Borrowed<Js5ResourceProvider> provider, bool discardPacked, bool discardUnpacked, bool rereads)
    : provider_(provider), discardPacked_(discardPacked), discardUnpacked_(discardUnpacked), rereads_(rereads) {}

Js5::~Js5() = default;

// ---- What there is -----------------------------------------------------------------------------

bool Js5::isIndexReady() {
    if (index_ != nullptr) return true;
    index_ = provider_->fetchIndex();
    return index_ != nullptr;
}

bool Js5::isGroupValid(int group) { return isIndexReady() && group >= 0 && group < index_->capacity && index_->groupCapacity(group) != 0; }
bool Js5::isFileValid(int group, int file) { return isGroupValid(group) && file >= 0 && file < index_->groupCapacity(group); }

int Js5::getChecksum() {
    if (!isIndexReady()) throw StateError("");
    return index_->checksum;
}

int Js5::getGroupChecksum(int group) { return isGroupValid(group) ? index_->groupChecksums.at(group) : 0; }

int Js5::capacity() { return isIndexReady() ? index_->capacity : -1; }
int Js5::getGroupCapacity(int group) { return isGroupValid(group) ? index_->groupCapacity(group) : 0; }

UniqueArray<int> Js5::getFileIds(int group) {
    if (!isGroupValid(group)) return {};
    if (!index_->fileIds(group).empty()) return index_->fileIds(group).clone();
    UniqueArray<int> all(index_->groupSizes.at(group));
    for (int i = 0; i < all.length(); i++) all[i] = i;
    return all;
}

int Js5::getGroupId(const Text& group) {
    if (!isIndexReady() || index_->groupNameHashes.empty()) return -1;  // an index can be without names
    const int id = placeOf(index_->groupNameHashes, group.toLowerCase().hash());
    return isGroupValid(id) ? id : -1;
}

int Js5::getFileId(int group, const Text& file) const {
    if (group >= index_->capacity) return -1;
    return placeOf(index_->fileNameHashes(group), file.toLowerCase().hash());
}

void Js5::discardNames(bool groups) {
    if (isIndexReady()) index_->discardNames(groups);
}

// ---- Getting it --------------------------------------------------------------------------------

void Js5::fetchGroup(int group) {
    const Array<int8_t> data = provider_->fetchGroup(group);
    if (data != nullptr) packed_[group] = data;
    else packed_.erase(group);
}

Array<int8_t> Js5::packed(int group) const {
    const auto found = packed_.find(group);
    return found == packed_.end() ? Array<int8_t>() : found->second;
}

bool Js5::isThere(int group) const { return packed_.count(group) != 0 || (rereads_ && provider_->isOnDisk(group)); }

bool Js5::isGroupReady(int group) {
    if (!isGroupValid(group)) return false;
    if (!isThere(group)) fetchGroup(group);
    return isThere(group);
}

bool Js5::isFileReady(int group, int file) { return isFileValid(group, file) && (isUnpacked(group, file) || isGroupReady(group)); }

bool Js5::isFileReady(const Text& group, const Text& file) {
    const int id = getGroupId(group);
    return id != -1 && isFileReady(id, getFileId(id, file));
}

bool Js5::isFileReady(int id) {
    if (!isIndexReady()) return false;
    if (index_->capacity == 1) return isFileReady(0, id);
    if (!isGroupValid(id)) return false;
    if (index_->groupCapacity(id) != 1) throw Error();
    return isFileReady(id, 0);
}

void Js5::prefetchGroup(int group) { provider_->prefetchGroup(group); }

bool Js5::fetchAll() {
    if (!isIndexReady()) return false;
    bool isReady = true;
    for (int group = 0; group < index_->capacity; group++) {
        if (!index_->hasGroup(group)) continue;
        if (!isThere(group)) fetchGroup(group);
        isReady &= isThere(group);
        if (rereads_ && provider_->isOnDisk(group)) packed_.erase(group);
    }
    return isReady;
}

int Js5::getPercentageComplete(int group) {
    if (!isGroupValid(group)) return 0;
    return isThere(group) ? 100 : provider_->getPercentageComplete(group);
}

int Js5::getPercentageComplete() {
    if (!isIndexReady()) return 0;
    int total = 0, complete = 0;
    for (int group = 0; group < index_->capacity; group++) {
        if (index_->groupSizes.at(group) == 0) continue;
        total += 100;
        complete += getPercentageComplete(group);
    }
    return total == 0 ? 100 : complete * 100 / total;
}

// ---- Files -------------------------------------------------------------------------------------

bool Js5::makeUnpacked(int group, int file, ArrayView<const int> key) {
    if (!isFileValid(group, file)) return false;
    if (isUnpacked(group, file) || unpack(group, key)) return true;
    fetchGroup(group);
    return unpack(group, key);
}

Array<int8_t> Js5::peekFile(int group, int file) {
    return makeUnpacked(group, file, {}) ? unpacked_[group].file(file) : Array<int8_t>();
}

Array<int8_t> Js5::fetchFile(int group, int file, ArrayView<const int> key) {
    if (!makeUnpacked(group, file, key)) return nullptr;
    Unpacked& files = unpacked_[group];
    const Array<int8_t> data = files.file(file);
    if (discardUnpacked_) {
        files.files[(size_t)file].start = -1;
        if (files.isEmpty()) unpacked_.erase(group);
    }
    return data;
}

Array<int8_t> Js5::fetchFile(const Text& group, const Text& file) {
    const int id = getGroupId(group);
    return id == -1 ? Array<int8_t>() : fetchFile(id, getFileId(id, file));
}

Array<int8_t> Js5::fetchFile(int id) {
    if (!isIndexReady()) return nullptr;
    if (index_->capacity == 1) return fetchFile(0, id);
    if (!isGroupValid(id)) return nullptr;
    if (index_->groupCapacity(id) != 1) throw Error();
    return fetchFile(id, 0);
}

std::unique_ptr<Js5GroupReader> Js5::readerOf(int group) {
    if (!isGroupValid(group)) return nullptr;
    if (packed(group) == nullptr) fetchGroup(group);
    const Array<int8_t> data = packed(group);
    if (rereads_ && provider_->isOnDisk(group)) packed_.erase(group);
    if (data == nullptr) return nullptr;
    std::vector<int> ids;
    for (int i = 0; i < index_->groupSizes.at(group); i++) ids.push_back(index_->fileId(group, i));
    try {
        return std::unique_ptr<Js5GroupReader>(new Js5GroupReader(data, ids));
    } catch (const Error&) {
        return nullptr;
    }
}

void Js5::discardUnpacked(int group) {
    unpacked_.erase(group);
}

void Js5::discardUnpacked() {
    unpacked_.clear();
}

// ---- Unpacking ---------------------------------------------------------------------------------

Array<int8_t> Js5::Unpacked::file(int number) const {
    if (!has(number)) return nullptr;
    const Place& place = files[(size_t)number];
    if (place.length == bytes.length()) return bytes;  // the only one
    const Array<int8_t> copy(place.length);
    copyElements(bytes, place.start, copy, 0, place.length);
    return copy;
}

bool Js5::Unpacked::isEmpty() const {
    return std::all_of(files.begin(), files.end(), [](const Place& place) { return place.start == -1; });
}

bool Js5::isUnpacked(int group, int file) const {
    const auto files = unpacked_.find(group);
    return files != unpacked_.end() && files->second.has(file);
}

Array<int8_t> Js5::uncompress(int group, ArrayView<const int> key) const {
    Array<int8_t> data = packed(group);
    if (!key.empty() && std::any_of(key.begin(), key.end(), [](int part) { return part != 0; })) {
        data = copyOf(data);
        Buffer(data).tinydec(key, data.length());
    }
    try {
        return Js5Compression::uncompress(data);
    } catch (const Error& error) {
        std::fprintf(stderr, "Group %d can't be unpacked (%s; %d bytes, checksum %d, should be %d, %s key)\n", group, error.what(), data.length(),
                     Buffer::crc32(data, data.length() - 2), index_->groupChecksums.at(group), key.empty() ? "without a" : "with a");
        return Array<int8_t>{0};
    }
}

// Not in the original: opening the bank wants items from nearly every group there is.
void Js5::forgetOthers(int group) {
    const size_t KEPT = 8;
    lastUnpacked_.erase(std::remove(lastUnpacked_.begin(), lastUnpacked_.end(), group), lastUnpacked_.end());
    lastUnpacked_.push_back(group);
    if (lastUnpacked_.size() <= KEPT) return;
    unpacked_.erase(lastUnpacked_.front());
    lastUnpacked_.erase(lastUnpacked_.begin());
}

bool Js5::unpack(int group, ArrayView<const int> key) {
    if (packed(group) == nullptr) return false;
    const int count = index_->groupSizes.at(group);
    Unpacked& files = unpacked_[group];
    files.files.resize((size_t)index_->groupCapacity(group));
    const auto place = [&](int i) -> Unpacked::Place& { return files.files[(size_t)index_->fileId(group, i)]; };
    bool isDone = true;
    for (int i = 0; i < count && isDone; i++) isDone = place(i).start != -1;
    if (isDone) return true;

    if (rereads_) forgetOthers(group);
    const Array<int8_t> data = uncompress(group, key);
    if (discardPacked_ || (rereads_ && provider_->isOnDisk(group))) packed_.erase(group);
    if (count == 1) {
        files.bytes = data;
        place(0).start = 0;
        place(0).length = data.length();
        return true;
    }
    // The files are cut into stripes: the first part of each file, then the second... At the end are the
    // lengths of the parts, each as the step from the one of the file before, and the number of stripes.
    const int stripes = data.at(data.length() - 1) & 0xFF;
    const int64_t lengthsSize = (int64_t)stripes * count * 4;
    if (lengthsSize > data.length() - 1) throw Error("Bad number of stripes");
    const int lengthsAt = data.length() - 1 - (int)lengthsSize;
    Buffer buffer(data);
    buffer.offset = lengthsAt;
    std::vector<Unpacked::Place> places((size_t)count);
    int sum = 0;
    for (int stripe = 0; stripe < stripes; stripe++) {
        int length = 0;
        for (Unpacked::Place& place : places) {
            const int64_t next = (int64_t)length + buffer.g4();
            if (next < 0 || next > lengthsAt - sum) throw Error("Bad length of a file");
            length = (int)next;
            place.length += length;
            sum += length;
        }
    }
    int start = 0;
    for (Unpacked::Place& place : places) {
        place.start = start;
        start += place.length;
    }
    if (stripes <= 1) {
        files.bytes = data;  // they are in one piece already
    } else {
        files.bytes = Array<int8_t>(sum);
        std::vector<int> filled((size_t)count);
        buffer.offset = lengthsAt;
        int from = 0;
        for (int stripe = 0; stripe < stripes; stripe++) {
            int length = 0;
            for (int i = 0; i < count; i++) {
                length += buffer.g4();
                copyElements(data, from, files.bytes, places[(size_t)i].start + filled[(size_t)i], length);
                from += length;
                filled[(size_t)i] += length;
            }
        }
    }
    for (int i = 0; i < count; i++) place(i) = places[(size_t)i];
    return true;
}

} // namespace rt4
