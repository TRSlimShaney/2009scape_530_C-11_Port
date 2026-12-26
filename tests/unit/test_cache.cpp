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
#include "DiskCache.h"
#include "cache/Js5.h"
#include "cache/Js5Compression.h"
#include "cache/Js5Index.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/Base37.h"
#include "core/Buffer.h"
#include "core/Files.h"
#include "core/IntHashTable.h"
#include "core/Text.h"

using namespace rt4;

namespace {

std::string S(int64_t v) { return std::to_string((long long)v); }
// java.util.zip.CRC32.getValue(): the same CRC, unsigned
int64_t crc(const Array<int8_t>& b) { return (int64_t)(uint32_t)Buffer::crc32(b, b.length()); }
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
            check("A " + S(archive) + " crc=" + S(ix->checksum) + " ver=" + S(ix->version) + " size=" + S(ix->size) + " cap=" + S(ix->capacity) +
                  " ids=" + S(crcInts(ix->groupIds)) + " sums=" + S(crcInts(ix->groupChecksums)) + " vers=" + S(crcInts(ix->groupVersions)) +
                  " names=" + S(crcInts(ix->groupNameHashes)) + " sizes=" + S(crcInts(ix->groupSizes)) + " caps=" + S(crcInts(ix->groupCapacities)) +
                  " name=" + S(ix->groupNameHashTable == nullptr ? -2 : ix->groupNameHashTable->get(ix->groupNameHashes.empty() ? 0 : ix->groupNameHashes[ix->groupIds[0]])));
            for (int gi = 0; gi < ix->groupIds.length(); gi++) {
                if (gi % parts != part) {
                    skip();
                    continue;
                }
                int g = ix->groupIds[gi];
                const std::string start = "G " + S(archive) + " " + S(g) + " c=" + S(js5->getGroupCapacity(g)) +
                                " fids=" + S(crcInts(ix->fileIds[g])) + " fnames=" + S(ix->fileNameHashes.empty() ? -1 : crcInts(ix->fileNameHashes[g]));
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
