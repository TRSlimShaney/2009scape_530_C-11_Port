// rt4/Js5.java -> C++11. Hand-ported.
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

// ---- Js5 -------------------------------------------------------------------

constexpr jboolean Js5::RAISE_EXCEPTIONS;

// client!ve.<init> (Lclient!v;ZZ)V
Js5::Js5(jvm::Ref<Js5ResourceProvider> provider, jboolean discardPacked, jboolean discardUnpacked) {
    this->provider = provider;
    this->discardPacked = discardPacked;
    this->discardUnpacked_ = discardUnpacked;
}

Js5::~Js5() {
}

// client!ve.a (B)Z
jboolean Js5::fetchAll() {
    if (!this->isIndexReady()) {
        return false;
    }
    jboolean success = true;
    for (jint i = 0; i < this->index->groupIds.length(); i++) {
        jint groupId = this->index->groupIds[i];
        if (this->packed[groupId] == nullptr) {
            this->fetchGroup(groupId);
            if (this->packed[groupId] == nullptr) {
                success = false;
            }
        }
    }
    return success;
}

// client!ve.a (II)I
jint Js5::getPercentageComplete(jint group) {
    if (this->isGroupValid(group)) {
        return this->packed[group] == nullptr ? this->provider->getPercentageComplete(group) : 100;
    } else {
        return 0;
    }
}

// client!ve.a (IZZ)V
void Js5::discardNames(jboolean groups) {
    if (!this->isIndexReady()) {
        return;
    }
    if (groups) {
        this->index->groupNameHashes = nullptr;
        this->index->groupNameHashTable = nullptr;
    }
    this->index->fileNameHashTables = nullptr;
    this->index->fileNameHashes = nullptr;
}

// client!ve.a (ILclient!na;)I
jint Js5::getPercentageComplete(jvm::Ref<JagString> group) {
    if (this->isIndexReady()) {
        Ref<JagString> lower = group->toLowerCase();
        jint groupId = this->index->groupNameHashTable->get(lower->getHash());
        return this->getPercentageComplete(groupId);
    } else {
        return 0;
    }
}

// client!ve.b (II)Z
jboolean Js5::isGroupReady(jint group) {
    if (!this->isGroupValid(group)) {
        return false;
    } else if (this->packed[group] == nullptr) {
        this->fetchGroup(group);
        return this->packed[group] != nullptr;
    } else {
        return true;
    }
}

// client!ve.b (B)I
jint Js5::getChecksum() {
    if (!this->isIndexReady()) {
        throw jvm::IllegalStateException("");
    }
    return this->index->checksum;
}

// client!ve.a (Lclient!na;B)I
jint Js5::getGroupId(jvm::Ref<JagString> group) {
    if (this->isIndexReady()) {
        Ref<JagString> lower = group->toLowerCase();
        jint groupId = this->index->groupNameHashTable->get(lower->getHash());
        return this->isGroupValid(groupId) ? groupId : -1;
    } else {
        return -1;
    }
}

// client!ve.b (I)I
jint Js5::capacity() {
    return this->isIndexReady() ? this->index->groupCapacities.length() : -1;
}

// client!ve.c (I)Z
jboolean Js5::isIndexReady() {
    if (this->index == nullptr) {
        this->index = this->provider->fetchIndex();
        if (this->index == nullptr) {
            return false;
        }
        this->unpacked = JArray<JArray<Ref<jvm::JObject> > >(this->index->capacity);
        this->packed = JArray<Ref<jvm::JObject> >(this->index->capacity);
    }
    return true;
}

// client!ve.a (ILclient!na;Lclient!na;)[B
jvm::JArray<jbyte> Js5::fetchFile(jvm::Ref<JagString> file, jvm::Ref<JagString> group) {
    if (!this->isIndexReady()) {
        return nullptr;
    }
    Ref<JagString> groupLower = group->toLowerCase();
    Ref<JagString> fileLower = file->toLowerCase();
    jint groupId = this->index->groupNameHashTable->get(groupLower->getHash());
    if (this->isGroupValid(groupId)) {
        jint fileId = this->index->fileNameHashTables[groupId]->get(fileLower->getHash());
        return this->fetchFile(groupId, fileId);
    } else {
        return nullptr;
    }
}

// client!ve.b (ILclient!na;)V
void Js5::prefetchGroup(jvm::Ref<JagString> group) {
    if (this->isIndexReady()) {
        Ref<JagString> lower = group->toLowerCase();
        jint groupId = this->index->groupNameHashTable->get(lower->getHash());
        this->prefetchGroup(groupId);
    }
}

// client!ve.a (Lclient!na;BLclient!na;)Z
jboolean Js5::isFileReady(jvm::Ref<JagString> file, jvm::Ref<JagString> group) {
    if (!this->isIndexReady()) {
        return false;
    }
    Ref<JagString> groupLower = group->toLowerCase();
    Ref<JagString> fileLower = file->toLowerCase();
    jint groupId = this->index->groupNameHashTable->get(groupLower->getHash());
    if (this->isGroupValid(groupId)) {
        jint fileId = this->index->fileNameHashTables[groupId]->get(fileLower->getHash());
        return this->isFileReady(fileId, groupId);
    } else {
        return false;
    }
}

// client!ve.a (I[III)[B
jvm::JArray<jbyte> Js5::fetchFile(jint group, jvm::JArray<jint> key, jint file) {
    if (!this->isFileValid(group, file)) {
        return nullptr;
    }
    if (this->unpacked[group] == nullptr || this->unpacked[group][file] == nullptr) {
        jboolean success = this->unpackGroup(group, key);
        if (!success) {
            this->fetchGroup(group);
            success = this->unpackGroup(group, key);
            if (!success) {
                return nullptr;
            }
        }
    }
    JArray<jbyte> bytes = ByteArray::unwrap(this->unpacked[group][file], false);
    if (this->discardUnpacked_) {
        this->unpacked[group][file] = nullptr;
        if (this->index->groupCapacities[group] == 1) {
            this->unpacked[group] = nullptr;
        }
    }
    return bytes;
}

// client!ve.a (BLclient!na;)Z
jboolean Js5::isGroupReady(jvm::Ref<JagString> group) {
    if (this->isIndexReady()) {
        Ref<JagString> lower = group->toLowerCase();
        jint groupId = this->index->groupNameHashTable->get(lower->getHash());
        return this->isGroupReady(groupId);
    } else {
        return false;
    }
}

// client!ve.c (II)V
void Js5::discardUnpacked(jint group) {
    if (this->isGroupValid(group) && this->unpacked != nullptr) {
        this->unpacked[group] = nullptr;
    }
}

// client!ve.a (BII)Z
jboolean Js5::isFileReady(jint file, jint group) {
    if (!this->isFileValid(group, file)) {
        return false;
    } else if (this->unpacked[group] != nullptr && this->unpacked[group][file] != nullptr) {
        return true;
    } else if (this->packed[group] == nullptr) {
        this->fetchGroup(group);
        return this->packed[group] != nullptr;
    } else {
        return true;
    }
}

// client!ve.a (ZI)Z
jboolean Js5::isGroupValid(jint group) {
    if (!this->isIndexReady()) {
        return false;
    } else if (group >= 0 && this->index->groupCapacities.length() > group && this->index->groupCapacities[group] != 0) {
        return true;
    } else if (RAISE_EXCEPTIONS) {
        throw jvm::IllegalArgumentException(jvm::toString(group));
    } else {
        return false;
    }
}

// client!ve.d (II)V
void Js5::prefetchGroup(jint group) {
    this->provider->prefetchGroup(group);
}

// client!ve.a (IZ[I)Z
jboolean Js5::unpackGroup(jint group, jvm::JArray<jint> key) {
    if (!this->isGroupValid(group)) {
        return false;
    } else if (this->packed[group] == nullptr) {
        return false;
    } else {
        JArray<jint> fileIds = this->index->fileIds[group];
        jint groupSize = this->index->groupSizes[group];
        if (this->unpacked[group] == nullptr) {
            this->unpacked[group] = JArray<Ref<jvm::JObject> >(this->index->groupCapacities[group]);
        }
        jboolean valid = true;
        JArray<Ref<jvm::JObject> > unpacked = this->unpacked[group];
        for (jint i = 0; i < groupSize; i++) {
            jint fileId;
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
        JArray<jbyte> compressed;
        if (key == nullptr || (key[0] == 0 && key[1] == 0 && key[2] == 0 && key[3] == 0)) {
            compressed = ByteArray::unwrap(this->packed[group], false);
        } else {
            compressed = ByteArray::unwrap(this->packed[group], true);
            Ref<Buffer> buffer = jnew<Buffer>(compressed);
            buffer->tinydec(key, buffer->data.length());
        }
        JArray<jbyte> uncompressed;
        try {
            uncompressed = Js5Compression::uncompress(compressed);
        } catch (const jvm::RuntimeException& ex) {
            std::fprintf(stderr, "%s\n", ex.what());  // ex.printStackTrace()
            std::printf("T3 - %s,%d,%d,%d,%d,%d,%d\n", key != nullptr ? "true" : "false", group, compressed.length(),
                        Buffer::crc32(compressed, compressed.length()), Buffer::crc32(compressed, compressed.length() - 2),
                        this->index->groupChecksums[group], this->index->checksum);
            uncompressed = JArray<jbyte>{0};
        }
        if (this->discardPacked) {
            this->packed[group] = nullptr;
        }
        jint start;
        if (groupSize > 1) {
            start = uncompressed.length();
            jint position = start - 1;
            jint stripes = uncompressed[position] & 0xFF;
            jint bufferPosition = position - groupSize * stripes * 4;
            Ref<Buffer> buffer = jnew<Buffer>(uncompressed);
            buffer->offset = bufferPosition;
            JArray<jint> lens(groupSize);
            jint len;
            jint j;
            for (jint i = 0; i < stripes; i++) {
                len = 0;
                for (j = 0; j < groupSize; j++) {
                    len += buffer->g4();
                    lens[j] += len;
                }
            }
            JArray<JArray<jbyte> > extracted(groupSize);
            for (len = 0; len < groupSize; len++) {
                extracted[len] = JArray<jbyte>(lens[len]);
                lens[len] = 0;
            }
            buffer->offset = bufferPosition;
            len = 0;
            jint off;
            for (j = 0; j < stripes; j++) {
                off = 0;
                for (jint k = 0; k < groupSize; k++) {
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
                if (this->discardUnpacked_) {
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
            if (this->discardUnpacked_) {
                unpacked[start] = uncompressed.toObject();
            } else {
                unpacked[start] = ByteArray::wrap(uncompressed);
            }
        }
        return true;
    }
}

// client!ve.a (IBI)[B
jvm::JArray<jbyte> Js5::fetchFile(jint group, jint file) {
    return this->fetchFile(group, nullptr, file);
}

// client!ve.b (ZI)V
void Js5::fetchGroup(jint group) {
    if (this->discardPacked) {
        this->packed[group] = this->provider->fetchGroup(group).toObject();
    } else {
        this->packed[group] = ByteArray::wrap(this->provider->fetchGroup(group));
    }
}

// client!ve.a (Lclient!na;I)Z
jboolean Js5::isGroupNameValid(jvm::Ref<JagString> group) {
    if (this->isIndexReady()) {
        Ref<JagString> lower = group->toLowerCase();
        jint groupId = this->index->groupNameHashTable->get(lower->getHash());
        return groupId >= 0;
    } else {
        return false;
    }
}

// client!ve.c (B)I
jint Js5::getPercentageComplete() {
    if (!this->isIndexReady()) {
        return 0;
    }
    jint total = 0;
    jint complete = 0;
    for (jint i = 0; i < this->packed.length(); i++) {
        if (this->index->groupSizes[i] > 0) {
            total += 100;
            complete += this->getPercentageComplete(i);
        }
    }
    if (total == 0) {
        return 100;
    } else {
        return complete * 100 / total;
    }
}

// client!ve.d (B)V
void Js5::discardUnpacked() {
    if (this->unpacked != nullptr) {
        jvm::fill(this->unpacked, JArray<Ref<jvm::JObject> >());
    }
}

// client!ve.e (II)[B
jvm::JArray<jbyte> Js5::fetchFile(jint id) {
    if (!this->isIndexReady()) {
        return nullptr;
    } else if (this->index->groupCapacities.length() == 1) {
        return this->fetchFile(0, id);
    } else if (!this->isGroupValid(id)) {
        return nullptr;
    } else if (this->index->groupCapacities[id] == 1) {
        return this->fetchFile(id, 0);
    } else {
        throw jvm::RuntimeException();
    }
}

// client!ve.a (III)Z
jboolean Js5::isFileValid(jint group, jint file) {
    if (!this->isIndexReady()) {
        return false;
    } else if (group >= 0 && file >= 0 && this->index->groupCapacities.length() > group && this->index->groupCapacities[group] > file) {
        return true;
    } else if (RAISE_EXCEPTIONS) {
        throw jvm::IllegalArgumentException(jvm::toString(group) + "," + jvm::toString(file));
    } else {
        return false;
    }
}

// client!ve.b (III)[B
jvm::JArray<jbyte> Js5::fetchFileNoDiscard(jint file, jint group) {
    if (!this->isFileValid(group, file)) {
        return nullptr;
    }
    if (this->unpacked[group] == nullptr || this->unpacked[group][file] == nullptr) {
        jboolean success = this->unpackGroup(group, nullptr);
        if (!success) {
            this->fetchGroup(group);
            success = this->unpackGroup(group, nullptr);
            if (!success) {
                return nullptr;
            }
        }
    }
    return ByteArray::unwrap(this->unpacked[group][file], false);
}

// client!ve.a (BI)[I
jvm::JArray<jint> Js5::getFileIds(jint group) {
    if (!this->isGroupValid(group)) {
        return nullptr;
    }
    JArray<jint> fileIds = this->index->fileIds[group];
    if (fileIds == nullptr) {
        fileIds = JArray<jint>(this->index->groupSizes[group]);
        jint i = 0;
        while (fileIds.length() > i) {
            fileIds[i] = i;  // Java: fileIds[i] = i++;
            i++;
        }
    }
    return fileIds;
}

// client!ve.a (IB)I
jint Js5::getGroupCapacity(jint group) {
    return this->isGroupValid(group) ? this->index->groupCapacities[group] : 0;
}

// client!ve.f (II)Z
jboolean Js5::isFileReady(jint id) {
    if (!this->isIndexReady()) {
        return false;
    } else if (this->index->groupCapacities.length() == 1) {
        return this->isFileReady(id, 0);
    } else if (!this->isGroupValid(id)) {
        return false;
    } else if (this->index->groupCapacities[id] == 1) {
        return this->isFileReady(0, id);
    } else {
        throw jvm::RuntimeException();
    }
}


} // namespace rt4
