// Reads the archives of a cache folder straight from the disk, without the client's download queues.
#ifndef RT4_TESTS_DISKCACHE_H
#define RT4_TESTS_DISKCACHE_H

#include <string>

#include "cache/Cache.h"
#include "cache/FileOnDisk.h"
#include "cache/Js5.h"
#include "cache/Js5Index.h"
#include "cache/Js5ResourceProvider.h"
#include "core/Buffer.h"
#include "jvm/jvm.h"

namespace {

using namespace rt4;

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

class DiskCache {
public:
    void open(const std::string& folder) {
        folder_ = folder;
        data = file("dat2");
        masterIndex = file("idx255");
        master_ = jvm::jnew<Cache>(255, data, masterIndex, 500000);
    }

    Ref<FileOnDisk> file(const std::string& extension) const {
        return jvm::jnew<FileOnDisk>(folder_ + "/main_file_cache." + extension, FileOnDisk::READ);
    }

    Ref<DiskProvider> provider(int archive) const {
        return jvm::jnew<DiskProvider>(master_, jvm::jnew<Cache>(archive, data, file("idx" + std::to_string(archive)), 1000000), archive);
    }

    Ref<Js5> archive(int number) const { return jvm::jnew<Js5>(provider(number), false, false); }

    const std::string& folder() const { return folder_; }

    Ref<FileOnDisk> data, masterIndex;

private:
    std::string folder_;
    Ref<Cache> master_;
};

} // namespace

#endif
