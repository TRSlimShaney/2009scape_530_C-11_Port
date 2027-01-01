// Phase 1 milestone: read every archive, group and file of a JS5 disk cache through the port
// (FileOnDisk -> Cache -> Js5Index -> Js5) and compare with the golden file that
// tools/java-oracle/CacheOracle.java wrote from the Java client. Mirrors that program.
//
//   test_cache <cache dir> <golden.txt>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>

#include "../support/OriginalNames.h"
#include "cache/DiskCache.h"
#include "cache/Js5.h"
#include "cache/Js5CacheQueue.h"
#include "cache/Js5CachedResourceProvider.h"
#include "cache/Js5Compression.h"
#include "cache/Js5Index.h"
#include "cache/Js5MasterIndex.h"
#include "cache/Js5NetQueue.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/Base37.h"
#include "core/Buffer.h"
#include "core/Files.h"
#include "core/Text.h"

using namespace rt4;

namespace {

std::string S(int64_t v) { return std::to_string((long long)v); }
// java.util.zip.CRC32.getValue(): the same CRC, unsigned
int64_t crc(const Array<int8_t>& b) { return (int64_t)(uint32_t)Buffer::crc32(b, b.length()); }
// An archive that keeps no packed groups gives the same files, any number of times.
class SureProvider : public DiskProvider {
public:
    using DiskProvider::DiskProvider;
    bool isOnDisk(int) const override { return true; }
};

void rereads(DiskCache& cache) {
    const int CONFIGS = 2;
    const Borrowed<Js5> usual = cache.archive(CONFIGS);
    const Owned<Js5> sparing = makeOwned<Js5>(cache.provider<SureProvider>(CONFIGS), false, true, true);
    if (!usual->fetchAll() || !sparing->fetchAll()) throw Error("Not all there");
    for (int group = 0; group < usual->capacity(); group++)
        for (const int file : usual->getFileIds(group))
            for (int time = 0; time < 2; time++) {
                const Array<int8_t> one = usual->fetchFile(group, file), other = sparing->fetchFile(group, file);
                if (one == nullptr || other == nullptr || one.length() != other.length() || !std::equal(one.data(), one.data() + one.length(), other.data())) throw Error("Another file");
                if (time == 0 && file % 50 != 0) break;
            }
}

// A console without a server makes the list of archives itself. Every index has to be taken as the right one then.
void listFromDrive(DiskCache& cache, int archives) {
    Cache indexes(255, cache.data, cache.masterIndex, 500000);
    int present = 0;
    while (present < archives && indexes.read(present) != nullptr) present++;
    const Owned<Js5NetQueue> server = makeOwned<Js5NetQueue>();
    const Owned<Js5CacheQueue> drive = makeOwned<Js5CacheQueue>();
    Js5MasterIndex list(server, drive);
    if (list.isReady()) throw Error("A list from nowhere");
    if (present < archives && list.makeFrom(indexes, archives)) throw Error("A list of what isn't there");
    if (!list.makeFrom(indexes, present) || !list.isReady()) throw Error("No list");
    for (int i = 0; i < present; i++) {
        Cache groups(i, cache.data, cache.file("idx" + S(i)), 1000000);
        if (list.getResourceProvider(i, Borrowed<Cache>(&groups), Borrowed<Cache>(&indexes)).fetchIndex() == nullptr) throw Error("Another index");
    }
    drive->quit();
}

// A group made up here: files 0, 2 and 5, each in two pieces. Its index is as it would be in a cache.
class PiecesProvider : public Js5ResourceProvider {
public:
    PiecesProvider() {
        Buffer index(100);
        index.p1(0);  // not packed
        index.p4(22);
        index.p1(5);  // the format
        index.p1(0);  // no names
        index.p2(1);  // one group, with number 0
        index.p2(0);
        index.p4(0);  // its checksum and version
        index.p4(0);
        index.p2(3);  // its files, each as the step from the one before
        index.p2(0);
        index.p2(2);
        index.p2(3);
        index_ = makeOwned<Js5Index>(index.data, Buffer::crc32(index.data, index.data.length()));
    }
    Borrowed<Js5Index> fetchIndex() override { return index_; }
    Array<int8_t> fetchGroup(int) override {
        const int PIECES[2][3] = {{3, 0, 1}, {2, 4, 0}};
        Buffer group(100);
        group.p1(0);
        group.p4(10 + 24 + 1);
        for (const int byte : {1, 2, 3, 50, 4, 5, 20, 21, 22, 23}) group.p1(byte);
        for (const auto& piece : PIECES) for (int i = 0; i < 3; i++) group.p4(piece[i] - (i == 0 ? 0 : piece[i - 1]));
        group.p1(2);
        return group.data;
    }
    void prefetchGroup(int) override {}
    int getPercentageComplete(int) override { return 100; }

private:
    Owned<Js5Index> index_;
};

void pieces() {
    for (const bool forgets : {false, true}) {
        PiecesProvider provider;
        Js5 archive(Borrowed<Js5ResourceProvider>(&provider), false, forgets);
        const auto isRight = [&](int file, const std::vector<int8_t>& expected) {
            const Array<int8_t> data = archive.fetchFile(0, file);
            return data != nullptr && data.length() == (int)expected.size() && std::equal(expected.begin(), expected.end(), data.begin());
        };
        for (int time = 0; time < 2; time++) {
            if (!isRight(0, {1, 2, 3, 4, 5}) || !isRight(0, {1, 2, 3, 4, 5}) || !isRight(5, {50}) || !isRight(2, {20, 21, 22, 23})) throw Error("Wrong pieces");
            if (archive.fetchFile(0, 1) != nullptr || archive.fetchFile(0, 6) != nullptr) throw Error("A file that isn't there");
            archive.discardUnpacked();
        }
    }
}

int64_t crcInts(ArrayView<const int> a) {
    if (a.empty()) return -1;
    Array<int8_t> bytes(a.length() * 4);
    for (int i = 0; i < a.length(); i++) {
        bytes[i * 4] = (int8_t)rt4::ushr(a[i], 24);
        bytes[i * 4 + 1] = (int8_t)rt4::ushr(a[i], 16);
        bytes[i * 4 + 2] = (int8_t)rt4::ushr(a[i], 8);
        bytes[i * 4 + 3] = (int8_t)(a[i]);
    }
    return crc(bytes);
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: %s <cache dir> <golden.txt>\n", argv[0]);
        return 2;
    }
    std::string dir = argv[1];
    // "<part> <parts>": checks every parts-th group from the part-th on, so that ctest can run them side by side
    int part = argc > 4 ? std::atoi(argv[3]) : 0, parts = argc > 4 ? std::atoi(argv[4]) : 1;
    std::ifstream golden(argv[2], std::ios::binary);
    if (!golden) { std::fprintf(stderr, "cannot open %s\n", argv[2]); return 2; }


    int line = 0, mismatches = 0, skipped = 0;
    auto check = [&](const std::string& actual) {
        std::string expected;
        if (!std::getline(golden, expected)) expected = "<end of golden file>";
        if (!expected.empty() && expected[expected.size() - 1] == '\r') expected.erase(expected.size() - 1);
        ++line;
        if (expected != actual && ++mismatches <= 8)
            std::fprintf(stderr, "line %d\n  java: %.400s\n  c++ : %.400s\n", line, expected.c_str(), actual.c_str());
    };

    auto skip = [&]() {
        std::string other;
        if (!std::getline(golden, other)) ++mismatches;
        ++line;
        ++skipped;
    };

    try {
        DiskCache diskCache;
        diskCache.open(dir);
        int archives = (int)(diskCache.masterIndex->length() / 6);
        check("cache archives=" + S(archives) + " dat2=" + S(diskCache.data->length()));
        if (part == 0) rereads(diskCache);
        if (part == 0) pieces();
        if (part == 0) listFromDrive(diskCache, archives);
        for (int archive = 0; archive < archives; archive++) {
            if (files::length(dir + "/main_file_cache.idx" + S(archive)) < 0) {
                check("A " + S(archive) + " missing");
                continue;
            }
            Borrowed<DiskProvider> provider = diskCache.provider(archive);
            bool discard = archive % 2 == 0;
            Owned<Js5> js5 = makeOwned<Js5>(provider, discard, discard);
            int capacity;
            try {
                capacity = js5->capacity();
            } catch (const std::exception& t) {
                check("A " + S(archive) + " ERR " + originalName(t));
                continue;
            }
            if (capacity < 0) {
                check("A " + S(archive) + " noindex");
                continue;
            }
            Js5Index* const ix = provider->index.get();
            std::vector<int> ids, sizes, capacities;  // as the Java client keeps them
            for (int g = 0; g < ix->capacity; g++) {
                if (ix->hasGroup(g)) ids.push_back(g);
                sizes.push_back(ix->groupSizes[g]);
                capacities.push_back(ix->groupCapacity(g));
            }
            const auto crcOf = [](const std::vector<int>& a) { return crcInts(ArrayView<const int>(a.data(), (int)a.size())); };
            check("A " + S(archive) + " crc=" + S(ix->checksum) + " ver=" + S(ix->version) + " size=" + S(ix->size) + " cap=" + S(ix->capacity) +
                  " ids=" + S(crcOf(ids)) + " sums=" + S(crcInts(ix->groupChecksums)) + " vers=" + S(crcInts(ix->groupVersions)) +
                  " names=" + S(crcInts(ix->groupNameHashes)) + " sizes=" + S(crcOf(sizes)) + " caps=" + S(crcOf(capacities)) +
                  " name=" + S(ix->groupNameHashes.empty() ? -2 : (int)(std::find(ix->groupNameHashes.begin(), ix->groupNameHashes.end(), ix->groupNameHashes[ids[0]]) - ix->groupNameHashes.begin())));
            for (int gi = 0; gi < (int)ids.size(); gi++) {
                if (gi % parts != part) {
                    skip();
                    continue;
                }
                int g = ids[gi];
                const std::string start = "G " + S(archive) + " " + S(g) + " c=" + S(js5->getGroupCapacity(g)) +
                                " fids=" + S(crcInts(ix->fileIds(g))) + " fnames=" + S(crcInts(ix->fileNameHashes(g)));
                std::string s;
                for (int attempt = 0;; attempt++) {
                    s = start;
                    try {
                        UniqueArray<int> fileIds = js5->getFileIds(g);
                        for (int fi = 0; fi < fileIds.length(); fi++) {
                            int file = fileIds[fi];
                            Array<int8_t> data = js5->fetchFile(g, file);
                            s += " " + S(file) + ":";
                            if (data == nullptr) s += "null";
                            else s += S(data.length()) + ":" + S(crc(data));
                        }
                    } catch (const std::bad_alloc&) {
                        // A group whose key is unknown can claim to be up to 2 GB: the parts running side by
                        // side may not all have room at once. The Java client ran out for none of them.
                        if (attempt < 40) {
                            std::this_thread::sleep_for(std::chrono::milliseconds(500));
                            continue;
                        }
                        s += " ERR OutOfMemoryError";
                    } catch (const std::exception& t) {
                        s += std::string(" ERR ") + originalName(t);
                    }
                    break;
                }
                check(s);
            }
        }
    } catch (const std::exception& t) {
        std::fprintf(stderr, "uncaught %s\n", t.what());
        return 1;
    }
    std::string rest;
    if (std::getline(golden, rest) && !rest.empty()) {
        std::fprintf(stderr, "golden file has more lines than the port produced\n");
        ++mismatches;
    }
    std::printf("cache: %d lines compared, %d mismatches\n", line - skipped, mismatches);
    return mismatches ? 1 : 0;
}
