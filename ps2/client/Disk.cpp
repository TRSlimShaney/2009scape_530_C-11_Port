// In place of src/core/Files.cpp and src/cache/FileOnDisk.cpp
#include "Disk.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>

#include "cache/FileOnDisk.h"
#include "core/Errors.h"
#include "core/Files.h"

namespace disk {

namespace {

struct Part {  // of a file, that is in the pack
    uint32_t from, length;
    uint32_t reads, last;  // how often it is read, and when for the last time: the number of that read
    uint8_t* bytes;
};
struct File {
    std::string name;
    uint32_t length = 0;
    std::vector<Part> parts;  // in order
    std::FILE* real = nullptr;
};

std::vector<File> s_files;
std::string s_folder;
bool s_isPack = false;
uint32_t s_reads = 0;

int find(const std::string& path) {
    const std::string name = path.compare(0, s_folder.size(), s_folder) == 0 ? path.substr(s_folder.size()) : path;
    for (size_t i = 0; i < s_files.size(); i++) if (s_files[i].name == name) return (int)i;
    if (s_isPack || path == name) return -1;
    File file;
    file.name = name;
    file.real = std::fopen(path.c_str(), "rb");
    if (file.real == nullptr) return -1;
    std::fseek(file.real, 0, SEEK_END);
    file.length = (uint32_t)std::ftell(file.real);
    s_files.push_back(file);
    return (int)s_files.size() - 1;
}

void put(std::vector<uint8_t>& to, uint32_t number) { for (int i = 0; i < 4; i++) to.push_back((uint8_t)(number >> i * 8)); }

} // namespace

int missing = 0, written = 0;
bool keepsAll = false;

void useFolder(const std::string& folder) { s_folder = folder; }

// The number of files; of each its name with 60 letters, its length and the number of its parts; all the parts; their bytes
void usePack(const uint8_t* pack) {
    s_isPack = true;
    s_folder = "pack/";
    const uint8_t* at = pack;
    const auto number = [&at] {
        uint32_t value;
        std::memcpy(&value, at, 4);
        at += 4;
        return value;
    };
    s_files.resize(number());
    for (File& file : s_files) {
        file.name = reinterpret_cast<const char*>(at);
        at += 60;
        file.length = number();
        file.parts.resize(number());
    }
    for (File& file : s_files) {
        for (Part& part : file.parts) {
            part.from = number();
            part.length = number();
            part.reads = number();
            part.last = number();
        }
    }
    std::vector<Part*> all;
    for (File& file : s_files) {
        for (Part& part : file.parts) {
            part.bytes = const_cast<uint8_t*>(at);
            at += part.length;
            all.push_back(&part);
        }
    }
    // Those that stay longest come first, so that what is given back lies together.
    std::sort(all.begin(), all.end(), [](const Part* a, const Part* b) { return a->last > b->last; });
    for (Part* const part : all) {
        uint8_t* const copy = static_cast<uint8_t*>(std::malloc(part->length));  // not new, which would count it as the client's
        std::memcpy(copy, part->bytes, part->length);
        part->bytes = copy;
    }
}

std::vector<uint8_t> makePack() {
    std::vector<uint8_t> pack;
    put(pack, (uint32_t)s_files.size());
    for (File& file : s_files) {
        std::vector<Part> joined;
        std::sort(file.parts.begin(), file.parts.end(), [](const Part& a, const Part& b) { return a.from < b.from; });
        for (const Part& part : file.parts) {
            if (joined.empty() || part.from >= joined.back().from + joined.back().length) joined.push_back(part);
            else {
                joined.back().length = std::max(joined.back().length, part.from + part.length - joined.back().from);
                joined.back().reads += part.reads;
                joined.back().last = std::max(joined.back().last, part.last);
            }
        }
        file.parts = joined;
        char name[60] = {};
        std::strncpy(name, file.name.c_str(), sizeof name - 1);
        pack.insert(pack.end(), name, name + sizeof name);
        put(pack, file.length);
        put(pack, (uint32_t)joined.size());
    }
    std::vector<uint8_t> bytes;
    for (File& file : s_files) {
        for (const Part& part : file.parts) {
            put(pack, part.from);
            put(pack, part.length);
            put(pack, part.reads);
            put(pack, part.last);
            const size_t before = bytes.size();
            bytes.resize(before + part.length);
            std::fseek(file.real, (long)part.from, SEEK_SET);
            if (std::fread(&bytes[before], 1, part.length, file.real) != part.length) throw rt4::IoError("Can't read " + file.name + " again");
        }
    }
    pack.insert(pack.end(), bytes.begin(), bytes.end());
    return pack;
}

static int read(int index, int64_t position, void* to, int length) {
    if (index < 0) return 0;
    File& file = s_files[(size_t)index];
    length = (int)std::max<int64_t>(0, std::min<int64_t>(length, (int64_t)file.length - position));
    if (length == 0) return 0;
    if (file.real != nullptr) {
        file.parts.push_back({(uint32_t)position, (uint32_t)length, 1, ++s_reads, nullptr});
        std::fseek(file.real, (long)position, SEEK_SET);
        return (int)std::fread(to, 1, (size_t)length, file.real);
    }
    const auto after = std::upper_bound(file.parts.begin(), file.parts.end(), (uint32_t)position, [](uint32_t from, const Part& part) { return from < part.from; });
    if (after == file.parts.begin() || (after - 1)->from + (after - 1)->length < (uint32_t)position + (uint32_t)length) {
        if (missing++ == 0) std::printf("not in the pack: %d bytes at %ld of %s\n", length, (long)position, file.name.c_str());
        throw rt4::IoError(file.name + " isn't in the pack there");
    }
    Part& part = *(after - 1);
    if (part.bytes == nullptr) {
        missing++;
        throw rt4::IoError(file.name + " was read there more often than on the PC");
    }
    std::memcpy(to, part.bytes + ((uint32_t)position - part.from), (size_t)length);
    if (part.reads > 0 && --part.reads == 0 && !keepsAll) {
        std::free(part.bytes);
        part.bytes = nullptr;
    }
    return length;
}

} // namespace disk

namespace rt4 {

namespace files {
std::FILE* open(const std::string&, const char*) { return nullptr; }  // the client's own settings are as at first
bool seek(std::FILE*, int64_t) { return false; }
int64_t length(std::FILE*) { return -1; }
int64_t length(const std::string& path) {
    const int file = disk::find(path);
    return file < 0 ? -1 : disk::s_files[(size_t)file].length;
}
bool isFolder(const std::string& path) { return path == disk::s_folder; }
bool makeFolder(const std::string&) { return true; }
bool remove(const std::string&) { return false; }
bool rename(const std::string&, const std::string&) { return false; }
} // namespace files

// position_ is the number of the file here, or -1 for one that is new and empty.
FileOnDisk::FileOnDisk(const std::string& path, Mode mode, int64_t maxLength) : path_(path), file_(nullptr), maxLength_(maxLength), length_(0), position_(disk::find(path)), writing_(false) {
    if (position_ < 0 && mode == READ) throw IoError(path);
    if (position_ >= 0) length_ = disk::s_files[(size_t)position_].length;
}
FileOnDisk::~FileOnDisk() {}
void FileOnDisk::close() {}
int FileOnDisk::read(int64_t position, void* to, int length) { return disk::read((int)position_, position, to, length); }
void FileOnDisk::readFully(int64_t position, void* to, int length) {
    if (read(position, to, length) < length) throw EndOfFile();
}
void FileOnDisk::write(int64_t, const void*, int) { disk::written++; }

} // namespace rt4
