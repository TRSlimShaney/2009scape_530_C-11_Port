#include "cache/Js5Index.h"

#include <algorithm>

#include "cache/Js5Compression.h"
#include "core/Buffer.h"
#include "core/Errors.h"
#include "core/IntHashTable.h"

namespace rt4 {

namespace {

// Numbers in rising order, each written as the step from the one before. Returns the last, or -1.
int readRising(Buffer& buffer, ArrayView<int> numbers) {
    int number = 0, last = -1;
    for (int& each : numbers) each = last = number += buffer.g2();
    return last;
}

UniqueArray<int> unnamed(int count) {
    UniqueArray<int> hashes(count);
    std::fill(hashes.begin(), hashes.end(), -1);
    return hashes;
}

} // namespace

Js5Index::Js5Index(const Array<int8_t>& data, int expectedChecksum) : checksum(Buffer::crc32(data, data.length())) {
    if (checksum != expectedChecksum) throw Error();
    Buffer buffer(Js5Compression::uncompress(data));
    decode(buffer);
}

void Js5Index::decode(Buffer& buffer) {
    const int format = buffer.g1();
    if (format != 5 && format != 6) throw Error();
    if (format == 6) version = buffer.g4();
    const bool hasNames = buffer.g1() != 0;
    size = buffer.g2();
    groupIds = UniqueArray<int>(size);
    capacity = readRising(buffer, groupIds) + 1;

    if (hasNames) {
        groupNameHashes = unnamed(capacity);
        for (const int group : groupIds) groupNameHashes[group] = buffer.g4();
        groupNameHashTable = makeOwned<IntHashTable>(groupNameHashes);
    }
    groupChecksums = UniqueArray<int>(capacity);
    for (const int group : groupIds) groupChecksums[group] = buffer.g4();
    groupVersions = UniqueArray<int>(capacity);
    for (const int group : groupIds) groupVersions[group] = buffer.g4();
    groupSizes = UniqueArray<int>(capacity);
    for (const int group : groupIds) groupSizes[group] = buffer.g2();
    groupCapacities = UniqueArray<int>(capacity);
    fileIds = UniqueArray<UniqueArray<int>>(capacity);
    for (const int group : groupIds) {
        UniqueArray<int> files(groupSizes[group]);
        groupCapacities[group] = readRising(buffer, files) + 1;
        if (groupCapacities[group] != files.length()) fileIds[group] = std::move(files);
    }
    if (!hasNames) return;

    fileNameHashes = UniqueArray<UniqueArray<int>>(capacity);
    fileNameHashTables = UniqueArray<Owned<IntHashTable>>(capacity);
    for (const int group : groupIds) {
        UniqueArray<int> hashes = unnamed(groupCapacities[group]);
        for (int i = 0; i < groupSizes[group]; i++) hashes[fileId(group, i)] = buffer.g4();
        fileNameHashTables[group] = makeOwned<IntHashTable>(hashes);
        fileNameHashes[group] = std::move(hashes);
    }
}

} // namespace rt4
