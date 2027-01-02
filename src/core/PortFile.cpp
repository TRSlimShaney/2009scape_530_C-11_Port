// See PortFile.h.
#include "core/PortFile.h"

#include <cstdio>

#include "core/Files.h"
#include "cache/UserFolder.h"

namespace rt4 {

namespace {

bool writeTo(const std::string& path, const std::string& text) {
    std::FILE* const file = files::open(path, "wb");
    if (file == nullptr) return false;
    const bool isWritten = std::fwrite(text.data(), 1, text.size(), file) == text.size();
    return std::fclose(file) == 0 && isWritten;
}

} // namespace

void PortFile::write(const std::string& name, const std::string& text) {
    const std::string path = UserFolder::path + name;
    const std::string beside = path + ".tmp";  // written first: what is there stays if this fails
    bool written = writeTo(beside, text);
    if (written) {
        files::remove(path);
        if (!files::rename(beside, path)) {  // not every drive of a console can
            written = writeTo(path, text);
            files::remove(beside);
        }
    }
    if (!written) std::fprintf(stderr, "Can't write %s\n", path.c_str());
}

std::string PortFile::read(const std::string& name) {
    std::string text;
    std::FILE* file = files::open(UserFolder::path + name, "rb");
    if (file == nullptr) return text;
    char part[1024];
    while (const size_t length = std::fread(part, 1, sizeof part, file)) text.append(part, length);
    std::fclose(file);
    return text;
}

} // namespace rt4
