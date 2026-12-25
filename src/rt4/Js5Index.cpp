#include "rt4/Js5Index.h"

#include "rt4/Buffer.h"
#include "rt4/IntHashTable.h"
#include "rt4/Js5Compression.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

Js5Index::Js5Index(jvm::JArray<int8_t> data, int expectedChecksum) {
    checksum = Buffer::crc32(data, data.length());
    if (expectedChecksum != checksum) {
        throw jvm::RuntimeException();
    }
    decode(data);
}

Js5Index::~Js5Index() {
}

void Js5Index::decode(jvm::JArray<int8_t> data) {
    Ref<Buffer> buffer = jnew<Buffer>(Js5Compression::uncompress(data));
    int formatVersion = buffer->g1();
    if (formatVersion != 5 && formatVersion != 6) {
        throw jvm::RuntimeException();
    }
    if (formatVersion >= 6) {
        version = buffer->g4();
    } else {
        version = 0;
    }
    int flags = buffer->g1();
    int delta = 0;
    size = buffer->g2();
    int maxGroupId = -1;
    groupIds = JArray<int>(size);
    int i;
    for (i = 0; i < size; i++) {
        delta += buffer->g2();
        groupIds[i] = delta;
        if (groupIds[i] > maxGroupId) {
            maxGroupId = groupIds[i];
        }
    }
    capacity = maxGroupId + 1;
    groupVersions = JArray<int>(capacity);
    fileIds = JArray<JArray<int> >(capacity);
    groupChecksums = JArray<int>(capacity);
    groupCapacities = JArray<int>(capacity);
    groupSizes = JArray<int>(capacity);
    if (flags != 0) {
        groupNameHashes = JArray<int>(capacity);
        for (i = 0; i < capacity; i++) {
            groupNameHashes[i] = -1;
        }
        for (i = 0; i < size; i++) {
            groupNameHashes[groupIds[i]] = buffer->g4();
        }
        groupNameHashTable = jnew<IntHashTable>(groupNameHashes);
    }
    for (i = 0; i < size; i++) {
        groupChecksums[groupIds[i]] = buffer->g4();
    }
    for (i = 0; i < size; i++) {
        groupVersions[groupIds[i]] = buffer->g4();
    }
    for (i = 0; i < size; i++) {
        groupSizes[groupIds[i]] = buffer->g2();
    }
    int groupId;
    int groupSize;
    int maxFileId;
    int fileId;
    for (i = 0; i < size; i++) {
        delta = 0;
        groupId = groupIds[i];
        groupSize = groupSizes[groupId];
        maxFileId = -1;
        fileIds[groupId] = JArray<int>(groupSize);
        for (fileId = 0; fileId < groupSize; fileId++) {
            delta += buffer->g2();
            int id = fileIds[groupId][fileId] = delta;
            if (id > maxFileId) {
                maxFileId = id;
            }
        }
        groupCapacities[groupId] = maxFileId + 1;
        if (maxFileId + 1 == groupSize) {
            fileIds[groupId] = nullptr;
        }
    }
    if (flags == 0) {
        return;
    }
    fileNameHashTables = JArray<Ref<IntHashTable> >(maxGroupId + 1);
    fileNameHashes = JArray<JArray<int> >(maxGroupId + 1);
    for (i = 0; i < size; i++) {
        groupId = groupIds[i];
        groupSize = groupSizes[groupId];
        fileNameHashes[groupId] = JArray<int>(groupCapacities[groupId]);
        for (maxFileId = 0; maxFileId < groupCapacities[groupId]; maxFileId++) {
            fileNameHashes[groupId][maxFileId] = -1;
        }
        for (maxFileId = 0; maxFileId < groupSize; maxFileId++) {
            if (fileIds[groupId] == nullptr) {
                fileId = maxFileId;
            } else {
                fileId = fileIds[groupId][maxFileId];
            }
            fileNameHashes[groupId][fileId] = buffer->g4();
        }
        fileNameHashTables[groupId] = jnew<IntHashTable>(fileNameHashes[groupId]);
    }
}

} // namespace rt4
