#include "cache/Js5Index.h"

#include <algorithm>

#include "cache/Js5Compression.h"
#include "core/Buffer.h"
#include "core/Errors.h"

namespace rt4 {

namespace {

const int HIGHEST = 1 << 20;  // no archive comes near this

// Numbers in rising order, each written as the step from the one before. Returns the last, or -1.
int readRising(Buffer& buffer, ArrayView<int> numbers) {
    int number = 0, last = -1;
    for (int& each : numbers) {
        each = last = number += buffer.g2();
        if (number > HIGHEST) throw Error("Bad number");
    }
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
        for (const int group : groupIds) groupNameHashes.at(group) = buffer.g4();
    }
    groupChecksums = UniqueArray<int>(capacity);
    for (const int group : groupIds) groupChecksums.at(group) = buffer.g4();
    groupVersions = UniqueArray<int>(capacity);
    for (const int group : groupIds) groupVersions.at(group) = buffer.g4();
    groupSizes = UniqueArray<int>(capacity);
    for (const int group : groupIds) groupSizes.at(group) = buffer.g2();
    groupCapacities = UniqueArray<int>(capacity);
    fileIds_.starts = unnamed(capacity);
    for (const int group : groupIds) {
        UniqueArray<int> files(groupSizes.at(group));
        groupCapacities.at(group) = readRising(buffer, files) + 1;
        if (groupCapacities.at(group) == files.length()) continue;
        fileIds_.starts.at(group) = (int)fileIds_.numbers.size();
        fileIds_.numbers.insert(fileIds_.numbers.end(), files.begin(), files.end());
    }
    fileIds_.numbers.shrink_to_fit();
    if (!hasNames) return;

    fileNameHashes_.starts = unnamed(capacity);
    std::vector<int>& all = fileNameHashes_.numbers;
    for (const int group : groupIds) {
        const size_t start = all.size();
        fileNameHashes_.starts.at(group) = (int)start;
        all.resize(start + (size_t)groupCapacities.at(group), -1);
        for (int i = 0; i < groupSizes.at(group); i++) all.at(start + (size_t)fileId(group, i)) = buffer.g4();
    }
    all.shrink_to_fit();
}

void Js5Index::discardNames(bool groups) {
    if (groups) groupNameHashes.clear();
    fileNameHashes_ = OfFiles();
}

} // namespace rt4
