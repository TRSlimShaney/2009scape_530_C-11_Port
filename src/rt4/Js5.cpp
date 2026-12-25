#include "rt4/Js5.h"

#include "rt4/Buffer.h"
#include "rt4/ByteArray.h"
#include "rt4/JagString.h"
#include "rt4/Js5Compression.h"
#include "rt4/IntHashTable.h"
#include "rt4/Js5Index.h"
#include "rt4/Js5ResourceProvider.h"
#include "rt4/gen/JavaExternals.h"
#include <cstdio>

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

constexpr bool Js5::RAISE_EXCEPTIONS;

Js5::Js5(jvm::Ref<Js5ResourceProvider> provider, bool discardPacked, bool discardUnpacked) {
    this->provider = provider;
    this->discardPacked = discardPacked;
    discardUnpacked_ = discardUnpacked;
}

Js5::~Js5() {
}

bool Js5::fetchAll() {
    if (!isIndexReady()) {
        return false;
    }
    bool success = true;
    for (int i = 0; i < index->groupIds.length(); i++) {
        int groupId = index->groupIds[i];
        if (packed[groupId] == nullptr) {
            fetchGroup(groupId);
            if (packed[groupId] == nullptr) {
                success = false;
            }
        }
    }
    return success;
}

int Js5::getPercentageComplete(int group) {
    if (isGroupValid(group)) {
        return packed[group] == nullptr ? provider->getPercentageComplete(group) : 100;
    } else {
        return 0;
    }
}

void Js5::discardNames(bool groups) {
    if (!isIndexReady()) {
        return;
    }
    if (groups) {
        index->groupNameHashes = nullptr;
        index->groupNameHashTable = nullptr;
    }
    index->fileNameHashTables = nullptr;
    index->fileNameHashes = nullptr;
}

int Js5::getPercentageComplete(jvm::Ref<JagString> group) {
    if (isIndexReady()) {
        Ref<JagString> lower = group->toLowerCase();
        int groupId = index->groupNameHashTable->get(lower->getHash());
        return getPercentageComplete(groupId);
    } else {
        return 0;
    }
}

bool Js5::isGroupReady(int group) {
    if (!isGroupValid(group)) {
        return false;
    } else if (packed[group] == nullptr) {
        fetchGroup(group);
        return packed[group] != nullptr;
    } else {
        return true;
    }
}

int Js5::getChecksum() {
    if (!isIndexReady()) {
        throw jvm::IllegalStateException("");
    }
    return index->checksum;
}

int Js5::getGroupId(jvm::Ref<JagString> group) {
    if (isIndexReady()) {
        Ref<JagString> lower = group->toLowerCase();
        int groupId = index->groupNameHashTable->get(lower->getHash());
        return isGroupValid(groupId) ? groupId : -1;
    } else {
        return -1;
    }
}

int Js5::capacity() {
    return isIndexReady() ? index->groupCapacities.length() : -1;
}

bool Js5::isIndexReady() {
    if (index == nullptr) {
        index = provider->fetchIndex();
        if (index == nullptr) {
            return false;
        }
        unpacked = JArray<JArray<Ref<jvm::JObject> > >(index->capacity);
        packed = JArray<Ref<jvm::JObject> >(index->capacity);
    }
    return true;
}

jvm::JArray<int8_t> Js5::fetchFile(jvm::Ref<JagString> file, jvm::Ref<JagString> group) {
    if (!isIndexReady()) {
        return nullptr;
    }
    Ref<JagString> groupLower = group->toLowerCase();
    Ref<JagString> fileLower = file->toLowerCase();
    int groupId = index->groupNameHashTable->get(groupLower->getHash());
    if (isGroupValid(groupId)) {
        int fileId = index->fileNameHashTables[groupId]->get(fileLower->getHash());
        return fetchFile(groupId, fileId);
    } else {
        return nullptr;
    }
}

void Js5::prefetchGroup(jvm::Ref<JagString> group) {
    if (isIndexReady()) {
        Ref<JagString> lower = group->toLowerCase();
        int groupId = index->groupNameHashTable->get(lower->getHash());
        prefetchGroup(groupId);
    }
}

bool Js5::isFileReady(jvm::Ref<JagString> file, jvm::Ref<JagString> group) {
    if (!isIndexReady()) {
        return false;
    }
    Ref<JagString> groupLower = group->toLowerCase();
    Ref<JagString> fileLower = file->toLowerCase();
    int groupId = index->groupNameHashTable->get(groupLower->getHash());
    if (isGroupValid(groupId)) {
        int fileId = index->fileNameHashTables[groupId]->get(fileLower->getHash());
        return isFileReady(fileId, groupId);
    } else {
        return false;
    }
}

jvm::JArray<int8_t> Js5::fetchFile(int group, jvm::JArray<int> key, int file) {
    if (!isFileValid(group, file)) {
        return nullptr;
    }
    if (unpacked[group] == nullptr || unpacked[group][file] == nullptr) {
        bool success = unpackGroup(group, key);
        if (!success) {
            fetchGroup(group);
            success = unpackGroup(group, key);
            if (!success) {
                return nullptr;
            }
        }
    }
    JArray<int8_t> bytes = ByteArray::unwrap(unpacked[group][file], false);
    if (discardUnpacked_) {
        unpacked[group][file] = nullptr;
        if (index->groupCapacities[group] == 1) {
            unpacked[group] = nullptr;
        }
    }
    return bytes;
}

bool Js5::isGroupReady(jvm::Ref<JagString> group) {
    if (isIndexReady()) {
        Ref<JagString> lower = group->toLowerCase();
        int groupId = index->groupNameHashTable->get(lower->getHash());
        return isGroupReady(groupId);
    } else {
        return false;
    }
}

void Js5::discardUnpacked(int group) {
    if (isGroupValid(group) && unpacked != nullptr) {
        unpacked[group] = nullptr;
    }
}

bool Js5::isFileReady(int file, int group) {
    if (!isFileValid(group, file)) {
        return false;
    } else if (unpacked[group] != nullptr && unpacked[group][file] != nullptr) {
        return true;
    } else if (packed[group] == nullptr) {
        fetchGroup(group);
        return packed[group] != nullptr;
    } else {
        return true;
    }
}

bool Js5::isGroupValid(int group) {
    if (!isIndexReady()) {
        return false;
    } else if (group >= 0 && index->groupCapacities.length() > group && index->groupCapacities[group] != 0) {
        return true;
    } else if (RAISE_EXCEPTIONS) {
        throw jvm::IllegalArgumentException(jvm::toString(group));
    } else {
        return false;
    }
}

void Js5::prefetchGroup(int group) {
    provider->prefetchGroup(group);
}

bool Js5::unpackGroup(int group, jvm::JArray<int> key) {
    if (!isGroupValid(group)) {
        return false;
    } else if (packed[group] == nullptr) {
        return false;
    } else {
        JArray<int> fileIds = index->fileIds[group];
        int groupSize = index->groupSizes[group];
        if (this->unpacked[group] == nullptr) {
            this->unpacked[group] = JArray<Ref<jvm::JObject> >(index->groupCapacities[group]);
        }
        bool valid = true;
        JArray<Ref<jvm::JObject> > unpacked = this->unpacked[group];
        for (int i = 0; i < groupSize; i++) {
            int fileId;
            if (fileIds == nullptr) {
                fileId = i;
            } else {
                fileId = fileIds[i];
            }
            if (unpacked[fileId] == nullptr) {
                valid = false;
                break;
            }
        }
        if (valid) {
            return true;
        }
        JArray<int8_t> compressed;
        if (key == nullptr || (key[0] == 0 && key[1] == 0 && key[2] == 0 && key[3] == 0)) {
            compressed = ByteArray::unwrap(packed[group], false);
        } else {
            compressed = ByteArray::unwrap(packed[group], true);
            Ref<Buffer> buffer = jnew<Buffer>(compressed);
            buffer->tinydec(key, buffer->data.length());
        }
        JArray<int8_t> uncompressed;
        try {
            uncompressed = Js5Compression::uncompress(compressed);
        } catch (const jvm::RuntimeException& ex) {
            std::fprintf(stderr, "%s\n", ex.what());  // ex.printStackTrace()
            std::printf("T3 - %s,%d,%d,%d,%d,%d,%d\n", key != nullptr ? "true" : "false", group, compressed.length(),
                        Buffer::crc32(compressed, compressed.length()), Buffer::crc32(compressed, compressed.length() - 2),
                        index->groupChecksums[group], index->checksum);
            uncompressed = JArray<int8_t>{0};
        }
        if (discardPacked) {
            packed[group] = nullptr;
        }
        int start;
        if (groupSize > 1) {
            start = uncompressed.length();
            int position = start - 1;
            int stripes = uncompressed[position] & 0xFF;
            int bufferPosition = position - groupSize * stripes * 4;
            Ref<Buffer> buffer = jnew<Buffer>(uncompressed);
            buffer->offset = bufferPosition;
            JArray<int> lens(groupSize);
            int len;
            int j;
            for (int i = 0; i < stripes; i++) {
                len = 0;
                for (j = 0; j < groupSize; j++) {
                    len += buffer->g4();
                    lens[j] += len;
                }
            }
            JArray<JArray<int8_t> > extracted(groupSize);
            for (len = 0; len < groupSize; len++) {
                extracted[len] = JArray<int8_t>(lens[len]);
                lens[len] = 0;
            }
            buffer->offset = bufferPosition;
            len = 0;
            int off;
            for (j = 0; j < stripes; j++) {
                off = 0;
                for (int k = 0; k < groupSize; k++) {
                    off += buffer->g4();
                    JagString::copy(uncompressed, len, extracted[k], lens[k], off);
                    len += off;
                    lens[k] += off;
                }
            }
            for (j = 0; j < groupSize; j++) {
                if (fileIds == nullptr) {
                    off = j;
                } else {
                    off = fileIds[j];
                }
                if (discardUnpacked_) {
                    unpacked[off] = extracted[j].toObject();
                } else {
                    unpacked[off] = ByteArray::wrap(extracted[j]);
                }
            }
        } else {
            if (fileIds == nullptr) {
                start = 0;
            } else {
                start = fileIds[0];
            }
            if (discardUnpacked_) {
                unpacked[start] = uncompressed.toObject();
            } else {
                unpacked[start] = ByteArray::wrap(uncompressed);
            }
        }
        return true;
    }
}

jvm::JArray<int8_t> Js5::fetchFile(int group, int file) {
    return fetchFile(group, nullptr, file);
}

void Js5::fetchGroup(int group) {
    if (discardPacked) {
        packed[group] = provider->fetchGroup(group).toObject();
    } else {
        packed[group] = ByteArray::wrap(provider->fetchGroup(group));
    }
}

bool Js5::isGroupNameValid(jvm::Ref<JagString> group) {
    if (isIndexReady()) {
        Ref<JagString> lower = group->toLowerCase();
        int groupId = index->groupNameHashTable->get(lower->getHash());
        return groupId >= 0;
    } else {
        return false;
    }
}

int Js5::getPercentageComplete() {
    if (!isIndexReady()) {
        return 0;
    }
    int total = 0;
    int complete = 0;
    for (int i = 0; i < packed.length(); i++) {
        if (index->groupSizes[i] > 0) {
            total += 100;
            complete += getPercentageComplete(i);
        }
    }
    if (total == 0) {
        return 100;
    } else {
        return complete * 100 / total;
    }
}

void Js5::discardUnpacked() {
    if (unpacked != nullptr) {
        jvm::fill(unpacked, JArray<Ref<jvm::JObject> >());
    }
}

jvm::JArray<int8_t> Js5::fetchFile(int id) {
    if (!isIndexReady()) {
        return nullptr;
    } else if (index->groupCapacities.length() == 1) {
        return fetchFile(0, id);
    } else if (!isGroupValid(id)) {
        return nullptr;
    } else if (index->groupCapacities[id] == 1) {
        return fetchFile(id, 0);
    } else {
        throw jvm::RuntimeException();
    }
}

bool Js5::isFileValid(int group, int file) {
    if (!isIndexReady()) {
        return false;
    } else if (group >= 0 && file >= 0 && index->groupCapacities.length() > group && index->groupCapacities[group] > file) {
        return true;
    } else if (RAISE_EXCEPTIONS) {
        throw jvm::IllegalArgumentException(jvm::toString(group) + "," + jvm::toString(file));
    } else {
        return false;
    }
}

jvm::JArray<int8_t> Js5::fetchFileNoDiscard(int file, int group) {
    if (!isFileValid(group, file)) {
        return nullptr;
    }
    if (unpacked[group] == nullptr || unpacked[group][file] == nullptr) {
        bool success = unpackGroup(group, nullptr);
        if (!success) {
            fetchGroup(group);
            success = unpackGroup(group, nullptr);
            if (!success) {
                return nullptr;
            }
        }
    }
    return ByteArray::unwrap(unpacked[group][file], false);
}

jvm::JArray<int> Js5::getFileIds(int group) {
    if (!isGroupValid(group)) {
        return nullptr;
    }
    JArray<int> fileIds = index->fileIds[group];
    if (fileIds == nullptr) {
        fileIds = JArray<int>(index->groupSizes[group]);
        int i = 0;
        while (fileIds.length() > i) {
            fileIds[i] = i;  // Java: fileIds[i] = i++;
            i++;
        }
    }
    return fileIds;
}

int Js5::getGroupCapacity(int group) {
    return isGroupValid(group) ? index->groupCapacities[group] : 0;
}

bool Js5::isFileReady(int id) {
    if (!isIndexReady()) {
        return false;
    } else if (index->groupCapacities.length() == 1) {
        return isFileReady(id, 0);
    } else if (!isGroupValid(id)) {
        return false;
    } else if (index->groupCapacities[id] == 1) {
        return isFileReady(0, id);
    } else {
        throw jvm::RuntimeException();
    }
}

} // namespace rt4
