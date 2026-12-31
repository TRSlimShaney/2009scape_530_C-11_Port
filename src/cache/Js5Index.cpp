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
    UniqueArray<int> groupIds(size);  // the numbers that are used
    capacity = readRising(buffer, groupIds) + 1;
    isUsed_.assign((size_t)capacity, false);
    for (const int group : groupIds) isUsed_[(size_t)group] = true;

    if (hasNames) {
        groupNameHashes = unnamed(capacity);
        for (const int group : groupIds) groupNameHashes.at(group) = buffer.g4();
    }
    groupChecksums = UniqueArray<int>(capacity);
    for (const int group : groupIds) groupChecksums.at(group) = buffer.g4();
    groupVersions = UniqueArray<int>(capacity);
    for (const int group : groupIds) groupVersions.at(group) = buffer.g4();
    groupSizes = UniqueArray<uint16_t>(capacity);
    for (const int group : groupIds) groupSizes.at(group) = (uint16_t)buffer.g2();
    for (const int group : groupIds) {
        UniqueArray<int> files(groupSizes.at(group));
        if (readRising(buffer, files) + 1 == files.length()) continue;
        fileIds_.begin(group);
        fileIds_.numbers.insert(fileIds_.numbers.end(), files.begin(), files.end());
    }
    fileIds_.numbers.shrink_to_fit();
    fileIds_.starts.shrink_to_fit();
    if (!hasNames) return;

    std::vector<int>& all = fileNameHashes_.numbers;
    for (const int group : groupIds) {
        const size_t start = all.size();
        fileNameHashes_.begin(group);
        all.resize(start + (size_t)groupCapacity(group), -1);
        for (int i = 0; i < groupSizes.at(group); i++) all.at(start + (size_t)fileId(group, i)) = buffer.g4();
    }
    all.shrink_to_fit();
    fileNameHashes_.starts.shrink_to_fit();
}

ArrayView<const int> Js5Index::OfFiles::of(int group, int count) const {
    const auto next = std::upper_bound(starts.begin(), starts.end(), group, [](int wanted, const Start& one) { return wanted < one.group; });
    if (next == starts.begin() || (next - 1)->group != group) return {};
    return ArrayView<const int>(numbers.data() + (next - 1)->at, count);
}

void Js5Index::discardNames(bool groups) {
    if (groups) groupNameHashes.clear();
    fileNameHashes_ = OfFiles();
}

} // namespace rt4
