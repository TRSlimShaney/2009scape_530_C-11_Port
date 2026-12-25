// Phase 1 milestone: read every archive, group and file of a JS5 disk cache through the port
// (FileOnDisk -> BufferedFile -> Cache -> Js5Index -> Js5) and compare with the golden file that
// tools/java-oracle/CacheOracle.java wrote from the Java client. Mirrors that program.
//
//   test_cache <cache dir> <golden.txt>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>

#include "jvm/jvm.h"
#include "cache/BufferedFile.h"
#include "cache/Bzip2Decompressor.h"
#include "cache/Cache.h"
#include "cache/FileOnDisk.h"
#include "cache/Js5.h"
#include "cache/Js5Compression.h"
#include "cache/Js5Index.h"
#include "cache/Js5ResourceProvider.h"
#include "core/Base37.h"
#include "core/Buffer.h"
#include "core/IntHashTable.h"
#include "core/JagString.h"

using namespace rt4;
using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

namespace {

class DiskProvider : public Js5ResourceProvider {
public:
    DiskProvider(const Ref<Cache>& master, const Ref<Cache>& cache, int archive) : master(master), cache(cache), archive(archive) {}

    Ref<Js5Index> fetchIndex() override {
        if (index != nullptr) return index;
        JArray<int8_t> data = master->read(archive);
        if (data == nullptr) return nullptr;
        index = jnew<Js5Index>(data, Buffer::crc32(data, data.length()));
        return index;
    }
    void prefetchGroup(int) override {}
    int getPercentageComplete(int) override { return 0; }
    JArray<int8_t> fetchGroup(int group) override {
        JArray<int8_t> data = cache->read(group);
        if (data == nullptr || data.length() <= 2) return nullptr;
        if (index->groupChecksums[group] != Buffer::crc32(0, data.length() - 2, data)) return nullptr;
        int version = ((data[data.length() - 2] & 0xFF) << 8) + (data[data.length() - 1] & 0xFF);
        if (version != (index->groupVersions[group] & 0xFFFF)) return nullptr;
        return data;
    }

    Ref<Cache> master, cache;
    int archive;
    Ref<Js5Index> index;
};

std::string S(int64_t v) { return std::to_string((long long)v); }
// java.util.zip.CRC32.getValue(): the same CRC, unsigned
int64_t crc(const JArray<int8_t>& b) { return (int64_t)(uint32_t)Buffer::crc32(b, b.length()); }
int64_t crcInts(const JArray<int>& a) {
    if (a == nullptr) return -1;
    JArray<int8_t> bytes(a.length() * 4);
    for (int i = 0; i < a.length(); i++) {
        bytes[i * 4] = jvm::i2b(jvm::iushr(a[i], 24));
        bytes[i * 4 + 1] = jvm::i2b(jvm::iushr(a[i], 16));
        bytes[i * 4 + 2] = jvm::i2b(jvm::iushr(a[i], 8));
        bytes[i * 4 + 3] = jvm::i2b(a[i]);
    }
    return crc(bytes);
}

Ref<BufferedFile> open(const jvm::String& path, int readBuffer) {
    return jnew<BufferedFile>(jnew<FileOnDisk>(jnew<jvm::File>(path), "r", -1LL), readBuffer, 0);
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

    Buffer::clinit();
    JagString::clinit();
    Base37::clinit();
    Js5Compression::clinit();
    Bzip2Decompressor::clinit();
    Cache::clinit();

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
        Ref<BufferedFile> dat = open(dir + "/main_file_cache.dat2", 5200);
        Ref<BufferedFile> idx255 = open(dir + "/main_file_cache.idx255", 6000);
        Ref<Cache> master = jnew<Cache>(255, dat, idx255, 500000);
        int archives = (int)(idx255->length() / 6);
        check("cache archives=" + S(archives) + " dat2=" + S(dat->length()));
        for (int archive = 0; archive < archives; archive++) {
            Ref<jvm::File> f = jnew<jvm::File>(dir + "/main_file_cache.idx" + S(archive));
            if (!f->exists()) {
                check("A " + S(archive) + " missing");
                continue;
            }
            Ref<BufferedFile> idx = open(f->getPath(), 6000);
            Ref<Cache> cache = jnew<Cache>(archive, dat, idx, 1000000);
            Ref<DiskProvider> provider = jnew<DiskProvider>(master, cache, archive);
            bool discard = archive % 2 == 0;
            Ref<Js5> js5 = jnew<Js5>(provider, discard, discard);
            int capacity;
            try {
                capacity = js5->capacity();
            } catch (const jvm::Throwable& t) {
                check("A " + S(archive) + " ERR " + t.getClassName());
                idx->close();
                continue;
            }
            if (capacity < 0) {
                check("A " + S(archive) + " noindex");
                idx->close();
                continue;
            }
            Ref<Js5Index> ix = provider->index;
            check("A " + S(archive) + " crc=" + S(ix->checksum) + " ver=" + S(ix->version) + " size=" + S(ix->size) + " cap=" + S(ix->capacity) +
                  " ids=" + S(crcInts(ix->groupIds)) + " sums=" + S(crcInts(ix->groupChecksums)) + " vers=" + S(crcInts(ix->groupVersions)) +
                  " names=" + S(crcInts(ix->groupNameHashes)) + " sizes=" + S(crcInts(ix->groupSizes)) + " caps=" + S(crcInts(ix->groupCapacities)) +
                  " name=" + S(ix->groupNameHashTable == nullptr ? -2 : ix->groupNameHashTable->get(ix->groupNameHashes == nullptr ? 0 : ix->groupNameHashes[ix->groupIds[0]])));
            for (int gi = 0; gi < ix->groupIds.length(); gi++) {
                if (gi % parts != part) {
                    skip();
                    continue;
                }
                int g = ix->groupIds[gi];
                const std::string start = "G " + S(archive) + " " + S(g) + " c=" + S(js5->getGroupCapacity(g)) +
                                " fids=" + S(crcInts(ix->fileIds[g])) + " fnames=" + S(ix->fileNameHashes == nullptr ? -1 : crcInts(ix->fileNameHashes[g]));
                std::string s;
                for (int attempt = 0;; attempt++) {
                    s = start;
                    try {
                        JArray<int> fileIds = js5->getFileIds(g);
                        for (int fi = 0; fi < fileIds.length(); fi++) {
                            int file = fileIds[fi];
                            JArray<int8_t> data = js5->fetchFile(g, file);
                            s += " " + S(file) + ":";
                            if (data == nullptr) s += "null";
                            else s += S(data.length()) + ":" + S(crc(data));
                        }
                    } catch (const jvm::OutOfMemoryError&) {
                        // A group whose key is unknown can claim to be up to 2 GB: the parts running side by
                        // side may not all have room at once. The Java client ran out for none of them.
                        if (attempt < 40) {
                            std::this_thread::sleep_for(std::chrono::milliseconds(500));
                            continue;
                        }
                        s += " ERR OutOfMemoryError";
                    } catch (const jvm::Throwable& t) {
                        s += std::string(" ERR ") + t.getClassName();
                    }
                    break;
                }
                check(s);
            }
            idx->close();
        }
        dat->close();
        idx255->close();
    } catch (const jvm::Throwable& t) {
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
