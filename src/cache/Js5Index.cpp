#include "cache/Js5Index.h"

#include <cstdint>

#include "core/Array.h"
#include "core/Errors.h"
#include "cache/Js5Compression.h"
#include "core/Buffer.h"
#include "core/IntHashTable.h"

namespace rt4 {

Js5Index::Js5Index(Array<int8_t> data, int expectedChecksum) {
    checksum = Buffer::crc32(data, data.length());
    if (expectedChecksum != checksum) {
        throw Error();
    }
    decode(data);
}

Js5Index::~Js5Index() = default;

void Js5Index::decode(Array<int8_t> data) {
    Ref<Buffer> buffer = makeRef<Buffer>(Js5Compression::uncompress(data));
    int formatVersion = buffer->g1();
    if (formatVersion != 5 && formatVersion != 6) {
        throw Error();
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
    groupIds = Array<int>(size);
    int i;
    for (i = 0; i < size; i++) {
        delta += buffer->g2();
        groupIds[i] = delta;
        if (groupIds[i] > maxGroupId) {
            maxGroupId = groupIds[i];
        }
    }
    capacity = maxGroupId + 1;
    groupVersions = Array<int>(capacity);
    fileIds = Array<Array<int>>(capacity);
    groupChecksums = Array<int>(capacity);
    groupCapacities = Array<int>(capacity);
    groupSizes = Array<int>(capacity);
    if (flags != 0) {
        groupNameHashes = Array<int>(capacity);
        for (i = 0; i < capacity; i++) {
            groupNameHashes[i] = -1;
        }
        for (i = 0; i < size; i++) {
            groupNameHashes[groupIds[i]] = buffer->g4();
        }
        groupNameHashTable = makeRef<IntHashTable>(groupNameHashes);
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
        fileIds[groupId] = Array<int>(groupSize);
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
    fileNameHashTables = Array<Ref<IntHashTable>>(maxGroupId + 1);
    fileNameHashes = Array<Array<int>>(maxGroupId + 1);
    for (i = 0; i < size; i++) {
        groupId = groupIds[i];
        groupSize = groupSizes[groupId];
        fileNameHashes[groupId] = Array<int>(groupCapacities[groupId]);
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
        fileNameHashTables[groupId] = makeRef<IntHashTable>(fileNameHashes[groupId]);
    }
}

} // namespace rt4
