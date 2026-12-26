#include "core/Files.h"

#include <sys/stat.h>
#ifdef _WIN32
#include <codecvt>
#include <direct.h>
#include <cwchar>
#include <io.h>
#include <locale>
#else
#include <unistd.h>
#endif

namespace rt4 {
namespace files {

#ifdef _WIN32
namespace {
std::wstring wide(const std::string& text) {
    return std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>>("?", L"?").from_bytes(text);
}
} // namespace

std::FILE* open(const std::string& path, const char* mode) { return _wfopen(wide(path).c_str(), wide(mode).c_str()); }
bool seek(std::FILE* file, int64_t position) { return _fseeki64(file, position, SEEK_SET) == 0; }
int64_t length(std::FILE* file) {
    struct _stat64 status;
    return _fstat64(_fileno(file), &status) == 0 ? (int64_t)status.st_size : -1;
}
int64_t length(const std::string& path) {
    struct _stat64 status;
    return _wstat64(wide(path).c_str(), &status) == 0 ? (int64_t)status.st_size : -1;
}
bool isFolder(const std::string& path) {
    // without a separator at the end, except after a drive
    const std::string trimmed = path.size() > 1 && (path.back() == '/' || path.back() == '\\') && path[path.size() - 2] != ':' ? path.substr(0, path.size() - 1) : path;
    struct _stat64 status;
    return _wstat64(wide(trimmed).c_str(), &status) == 0 && (status.st_mode & _S_IFDIR) != 0;
}
bool makeFolder(const std::string& path) { return _wmkdir(wide(path).c_str()) == 0; }
bool remove(const std::string& path) { return _wremove(wide(path).c_str()) == 0 || _wrmdir(wide(path).c_str()) == 0; }
bool rename(const std::string& from, const std::string& to) { return _wrename(wide(from).c_str(), wide(to).c_str()) == 0; }
#else
std::FILE* open(const std::string& path, const char* mode) { return std::fopen(path.c_str(), mode); }
bool seek(std::FILE* file, int64_t position) { return fseeko(file, (off_t)position, SEEK_SET) == 0; }
int64_t length(std::FILE* file) {
    struct stat status;
    return fstat(fileno(file), &status) == 0 ? (int64_t)status.st_size : -1;
}
int64_t length(const std::string& path) {
    struct stat status;
    return ::stat(path.c_str(), &status) == 0 ? (int64_t)status.st_size : -1;
}
bool isFolder(const std::string& path) {
    struct stat status;
    return ::stat(path.c_str(), &status) == 0 && S_ISDIR(status.st_mode);
}
bool makeFolder(const std::string& path) { return ::mkdir(path.c_str(), 0755) == 0; }
bool remove(const std::string& path) { return std::remove(path.c_str()) == 0; }
bool rename(const std::string& from, const std::string& to) { return std::rename(from.c_str(), to.c_str()) == 0; }
#endif

} // namespace files
} // namespace rt4
