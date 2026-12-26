// The file system, with paths in UTF-8 on every platform.
#ifndef RT4_CORE_FILES_H
#define RT4_CORE_FILES_H

#include <cstdint>
#include <cstdio>
#include <string>

namespace rt4 {
namespace files {

std::FILE* open(const std::string& path, const char* mode);  // as fopen
bool seek(std::FILE* file, int64_t position);                // from its start
int64_t length(std::FILE* file);                             // negative if that can't be told
int64_t length(const std::string& path);                     // negative if there is no such file
bool isFolder(const std::string& path);
bool makeFolder(const std::string& path);                // in one that is there
bool remove(const std::string& path);                    // a file, or a folder with nothing in it
bool rename(const std::string& from, const std::string& to);

} // namespace files
} // namespace rt4

#endif
