#include "cache/Js5.h"

#include <algorithm>
#include <cstdio>

#include "cache/Js5Compression.h"
#include "cache/Js5Index.h"
#include "cache/Js5ResourceProvider.h"
#include "core/Arrays.h"
#include "core/Buffer.h"
#include "core/Errors.h"
#include "core/IntHashTable.h"

namespace rt4 {

Js5::Js5(Borrowed<Js5ResourceProvider> provider, bool discardPacked, bool discardUnpacked)
    : provider_(provider), discardPacked_(discardPacked), discardUnpacked_(discardUnpacked) {}

Js5::~Js5() = default;

// ---- What there is -----------------------------------------------------------------------------

bool Js5::isIndexReady() {
    if (index_ != nullptr) return true;
    index_ = provider_->fetchIndex();
    if (index_ == nullptr) return false;
    packed_.resize((size_t)index_->capacity);
    unpacked_.resize((size_t)index_->capacity);
    return true;
}

bool Js5::isGroupValid(int group) { return isIndexReady() && group >= 0 && group < index_->capacity && index_->groupCapacities.at(group) != 0; }
bool Js5::isFileValid(int group, int file) { return isGroupValid(group) && file >= 0 && file < index_->groupCapacities.at(group); }

int Js5::getChecksum() {
    if (!isIndexReady()) throw StateError("");
    return index_->checksum;
}

int Js5::capacity() { return isIndexReady() ? index_->capacity : -1; }
int Js5::getGroupCapacity(int group) { return isGroupValid(group) ? index_->groupCapacities.at(group) : 0; }

UniqueArray<int> Js5::getFileIds(int group) {
    if (!isGroupValid(group)) return {};
    if (!index_->fileIds.at(group).empty()) return index_->fileIds.at(group).clone();
    UniqueArray<int> all(index_->groupSizes.at(group));
    for (int i = 0; i < all.length(); i++) all[i] = i;
    return all;
}

int Js5::getGroupId(const Text& group) {
    if (!isIndexReady() || index_->groupNameHashTable == nullptr) return -1;  // an index can be without names
    const int id = index_->groupNameHashTable->get(group.toLowerCase().hash());
    return isGroupValid(id) ? id : -1;
}

int Js5::getFileId(int group, const Text& file) const {
    if (group >= index_->fileNameHashTables.length() || index_->fileNameHashTables.at(group) == nullptr) return -1;
    return index_->fileNameHashTables.at(group)->get(file.toLowerCase().hash());
}

void Js5::discardNames(bool groups) {
    if (!isIndexReady()) return;
    if (groups) {
        index_->groupNameHashes.clear();
        index_->groupNameHashTable = nullptr;
    }
    index_->fileNameHashes.clear();
    index_->fileNameHashTables.clear();
}

// ---- Getting it --------------------------------------------------------------------------------

void Js5::fetchGroup(int group) { packed_[(size_t)group] = provider_->fetchGroup(group); }

bool Js5::isGroupReady(int group) {
    if (!isGroupValid(group)) return false;
    if (packed_[(size_t)group] == nullptr) fetchGroup(group);
    return packed_[(size_t)group] != nullptr;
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
    if (index_->groupCapacities.at(id) != 1) throw Error();
    return isFileReady(id, 0);
}

void Js5::prefetchGroup(int group) { provider_->prefetchGroup(group); }

bool Js5::fetchAll() {
    if (!isIndexReady()) return false;
    bool isReady = true;
    for (const int group : index_->groupIds) {
        if (packed_[(size_t)group] == nullptr) fetchGroup(group);
        isReady &= packed_[(size_t)group] != nullptr;
    }
    return isReady;
}

int Js5::getPercentageComplete(int group) {
    if (!isGroupValid(group)) return 0;
    return packed_[(size_t)group] == nullptr ? provider_->getPercentageComplete(group) : 100;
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
    return makeUnpacked(group, file, {}) ? unpacked_[(size_t)group][(size_t)file] : Array<int8_t>();
}

Array<int8_t> Js5::fetchFile(int group, int file, ArrayView<const int> key) {
    if (!makeUnpacked(group, file, key)) return nullptr;
    std::vector<Array<int8_t>>& files = unpacked_[(size_t)group];
    const Array<int8_t> data = files[(size_t)file];
    if (discardUnpacked_) {
        files[(size_t)file] = nullptr;
        if (files.size() == 1) files.clear();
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
    if (index_->groupCapacities.at(id) != 1) throw Error();
    return fetchFile(id, 0);
}

void Js5::discardUnpacked(int group) {
    if (isGroupValid(group)) unpacked_[(size_t)group].clear();
}

void Js5::discardUnpacked() {
    for (std::vector<Array<int8_t>>& files : unpacked_) files.clear();
}

// ---- Unpacking ---------------------------------------------------------------------------------

bool Js5::isUnpacked(int group, int file) const {
    const std::vector<Array<int8_t>>& files = unpacked_[(size_t)group];
    return !files.empty() && files[(size_t)file] != nullptr;
}

Array<int8_t> Js5::uncompress(int group, ArrayView<const int> key) const {
    Array<int8_t> data = packed_[(size_t)group];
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

bool Js5::unpack(int group, ArrayView<const int> key) {
    if (packed_[(size_t)group] == nullptr) return false;
    const int count = index_->groupSizes.at(group);
    std::vector<Array<int8_t>>& files = unpacked_[(size_t)group];
    files.resize((size_t)index_->groupCapacities.at(group));
    const auto file = [&](int i) -> Array<int8_t>& { return files[(size_t)index_->fileId(group, i)]; };
    bool isDone = true;
    for (int i = 0; i < count && isDone; i++) isDone = file(i) != nullptr;
    if (isDone) return true;

    const Array<int8_t> data = uncompress(group, key);
    if (discardPacked_) packed_[(size_t)group] = nullptr;
    if (count == 1) {
        file(0) = data;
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
    UniqueArray<int> lengths(count);
    int sum = 0;
    for (int stripe = 0; stripe < stripes; stripe++) {
        int length = 0;
        for (int& total : lengths) {
            const int64_t next = (int64_t)length + buffer.g4();
            if (next < 0 || next > lengthsAt - sum) throw Error("Bad length of a file");
            length = (int)next;
            total += length;
            sum += length;
        }
    }
    UniqueArray<Array<int8_t>> whole(count);
    for (int i = 0; i < count; i++) whole.at(i) = Array<int8_t>(lengths[i]);
    UniqueArray<int> filled(count);
    buffer.offset = lengthsAt;
    int from = 0;
    for (int stripe = 0; stripe < stripes; stripe++) {
        int length = 0;
        for (int i = 0; i < count; i++) {
            length += buffer.g4();
            copyElements(data, from, whole.at(i), filled.at(i), length);
            from += length;
            filled.at(i) += length;
        }
    }
    for (int i = 0; i < count; i++) file(i) = whole.at(i);
    return true;
}

} // namespace rt4
