// rt4/Js5Index.java -> C++11. Hand-ported.
#include "rt4/Js5Index.h"

#include "rt4/Buffer.h"
#include "rt4/IntHashTable.h"
#include "rt4/Js5Compression.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Js5Index --------------------------------------------------------------

// client!ii.<init> ([BI)V
Js5Index::Js5Index(jvm::JArray<jbyte> data, jint expectedChecksum) {
    this->checksum = Buffer::crc32(data, data.length());
    if (expectedChecksum != this->checksum) {
        throw jvm::RuntimeException();
    }
    this->decode(data);
}

Js5Index::~Js5Index() {
}

// client!ii.a (I[B)V
void Js5Index::decode(jvm::JArray<jbyte> data) {
    Ref<Buffer> buffer = jnew<Buffer>(Js5Compression::uncompress(data));
    jint formatVersion = buffer->g1();
    if (formatVersion != 5 && formatVersion != 6) {
        throw jvm::RuntimeException();
    }
    if (formatVersion >= 6) {
        this->version = buffer->g4();
    } else {
        this->version = 0;
    }
    jint flags = buffer->g1();
    jint delta = 0;
    this->size = buffer->g2();
    jint maxGroupId = -1;
    this->groupIds = JArray<jint>(this->size);
    jint i;
    for (i = 0; i < this->size; i++) {
        delta += buffer->g2();
        this->groupIds[i] = delta;
        if (this->groupIds[i] > maxGroupId) {
            maxGroupId = this->groupIds[i];
        }
    }
    this->capacity = maxGroupId + 1;
    this->groupVersions = JArray<jint>(this->capacity);
    this->fileIds = JArray<JArray<jint> >(this->capacity);
    this->groupChecksums = JArray<jint>(this->capacity);
    this->groupCapacities = JArray<jint>(this->capacity);
    this->groupSizes = JArray<jint>(this->capacity);
    if (flags != 0) {
        this->groupNameHashes = JArray<jint>(this->capacity);
        for (i = 0; i < this->capacity; i++) {
            this->groupNameHashes[i] = -1;
        }
        for (i = 0; i < this->size; i++) {
            this->groupNameHashes[this->groupIds[i]] = buffer->g4();
        }
        this->groupNameHashTable = jnew<IntHashTable>(this->groupNameHashes);
    }
    for (i = 0; i < this->size; i++) {
        this->groupChecksums[this->groupIds[i]] = buffer->g4();
    }
    for (i = 0; i < this->size; i++) {
        this->groupVersions[this->groupIds[i]] = buffer->g4();
    }
    for (i = 0; i < this->size; i++) {
        this->groupSizes[this->groupIds[i]] = buffer->g2();
    }
    jint groupId;
    jint groupSize;
    jint maxFileId;
    jint fileId;
    for (i = 0; i < this->size; i++) {
        delta = 0;
        groupId = this->groupIds[i];
        groupSize = this->groupSizes[groupId];
        maxFileId = -1;
        this->fileIds[groupId] = JArray<jint>(groupSize);
        for (fileId = 0; fileId < groupSize; fileId++) {
            delta += buffer->g2();
            jint id = this->fileIds[groupId][fileId] = delta;
            if (id > maxFileId) {
                maxFileId = id;
            }
        }
        this->groupCapacities[groupId] = maxFileId + 1;
        if (maxFileId + 1 == groupSize) {
            this->fileIds[groupId] = nullptr;
        }
    }
    if (flags == 0) {
        return;
    }
    this->fileNameHashTables = JArray<Ref<IntHashTable> >(maxGroupId + 1);
    this->fileNameHashes = JArray<JArray<jint> >(maxGroupId + 1);
    for (i = 0; i < this->size; i++) {
        groupId = this->groupIds[i];
        groupSize = this->groupSizes[groupId];
        this->fileNameHashes[groupId] = JArray<jint>(this->groupCapacities[groupId]);
        for (maxFileId = 0; maxFileId < this->groupCapacities[groupId]; maxFileId++) {
            this->fileNameHashes[groupId][maxFileId] = -1;
        }
        for (maxFileId = 0; maxFileId < groupSize; maxFileId++) {
            if (this->fileIds[groupId] == nullptr) {
                fileId = maxFileId;
            } else {
                fileId = this->fileIds[groupId][maxFileId];
            }
            this->fileNameHashes[groupId][fileId] = buffer->g4();
        }
        this->fileNameHashTables[groupId] = jnew<IntHashTable>(this->fileNameHashes[groupId]);
    }
}


} // namespace rt4
