// See PortFile.h.
#include "core/PortFile.h"

#include <cstdio>

#include "core/Files.h"
#include "cache/UserFolder.h"

namespace rt4 {

void PortFile::write(const std::string& name, const std::string& text) {
    const std::string path = UserFolder::path + name;
    const std::string beside = path + ".tmp";  // written first: what is there stays if this fails
    std::FILE* file = files::open(beside, "wb");
    bool written = file != nullptr && std::fwrite(text.data(), 1, text.size(), file) == text.size();
    if (file != nullptr) written = std::fclose(file) == 0 && written;
    if (written) {
        files::remove(path);
        written = files::rename(beside, path);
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
