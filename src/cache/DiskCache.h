// Reads the archives of a cache folder straight from the disk, without the client's download queues: for rt4-media and
// the tests.
#ifndef RT4_DISKCACHE_H
#define RT4_DISKCACHE_H

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "cache/Cache.h"
#include "cache/FileOnDisk.h"
#include "cache/Js5.h"
#include "cache/Js5Index.h"
#include "cache/Js5ResourceProvider.h"
#include "core/Array.h"
#include "core/Owned.h"
#include "core/Buffer.h"

namespace rt4 {

class DiskProvider : public Js5ResourceProvider {
public:
    DiskProvider(Borrowed<Cache> master, Owned<Cache> cache, int archive) : master(master), cache(std::move(cache)), archive(archive) {}

    Borrowed<Js5Index> fetchIndex() override {
        if (index != nullptr) return index;
        Array<int8_t> data = master->read(archive);
        if (data == nullptr) return nullptr;
        index = makeOwned<Js5Index>(data, Buffer::crc32(data, data.length()));
        return index;
    }
    void prefetchGroup(int) override {}
    int getPercentageComplete(int) override { return 0; }
    Array<int8_t> fetchGroup(int group) override {
        Array<int8_t> data = cache->read(group);
        if (data == nullptr || data.length() <= 2) return nullptr;
        if (index->groupChecksums[group] != Buffer::crc32(0, data.length() - 2, data)) return nullptr;
        int version = ((data[data.length() - 2] & 0xFF) << 8) + (data[data.length() - 1] & 0xFF);
        if (version != (index->groupVersions[group] & 0xFFFF)) return nullptr;
        return data;
    }

    Borrowed<Cache> master;
    Owned<Cache> cache;
    int archive;
    Owned<Js5Index> index;
};

class DiskCache {
public:
    void open(const std::string& folder) {
        folder_ = folder;
        data = file("dat2");
        masterIndex = file("idx255");
        master_ = rt4::makeOwned<Cache>(255, data, masterIndex, 500000);
    }

    Borrowed<FileOnDisk> file(const std::string& extension) {
        Owned<FileOnDisk>& file = files_[extension];
        if (file == nullptr) file = makeOwned<FileOnDisk>(folder_ + "/main_file_cache." + extension, FileOnDisk::READ);
        return file;
    }

    template <typename Provider = DiskProvider, typename... Args>
    Borrowed<DiskProvider> provider(int archive, Args... args) {
        providers_.push_back(Owned<DiskProvider>(new Provider(master_, rt4::makeOwned<Cache>(archive, data, file("idx" + std::to_string(archive)), 1000000), archive, args...)));
        return providers_.back();
    }

    template <typename Provider = DiskProvider, typename... Args>
    Borrowed<Js5> archive(int number, Args... args) {
        archives_.push_back(rt4::makeOwned<Js5>(provider<Provider>(number, args...), false, false));
        return archives_.back();
    }

    void closeArchives() {
        archives_.clear();
        providers_.clear();
    }

    const std::string& folder() const { return folder_; }

    Borrowed<FileOnDisk> data, masterIndex;

private:
    std::string folder_;
    std::map<std::string, Owned<FileOnDisk>> files_;
    Owned<Cache> master_;
    std::vector<Owned<DiskProvider>> providers_;
    std::vector<Owned<Js5>> archives_;
};

} // namespace rt4

#endif
