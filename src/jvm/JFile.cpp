#include "JFile.h"

#include <cerrno>
#include <cstring>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#include <io.h>
#else
#include <unistd.h>
#endif

namespace jvm {

namespace {

#ifdef _WIN32
std::wstring wide(const String& s) {
    std::u16string u = utf8ToUtf16(s);
    return std::wstring(u.begin(), u.end());
}
std::FILE* openFile(const String& path, const char* mode) {
    std::wstring m(mode, mode + std::strlen(mode));
    return _wfopen(wide(path).c_str(), m.c_str());
}
bool statFile(const String& path, struct _stat64* st) { return _wstat64(wide(path).c_str(), st) == 0; }
int seekFile(std::FILE* f, jlong pos) { return _fseeki64(f, pos, SEEK_SET); }
jlong sizeOf(std::FILE* f) {
    struct _stat64 st;
    if (_fstat64(_fileno(f), &st) != 0) return -1;
    return (jlong)st.st_size;
}
#else
std::FILE* openFile(const String& path, const char* mode) { return std::fopen(path.c_str(), mode); }
bool statFile(const String& path, struct stat* st) { return ::stat(path.c_str(), st) == 0; }
int seekFile(std::FILE* f, jlong pos) { return fseeko(f, (off_t)pos, SEEK_SET); }
jlong sizeOf(std::FILE* f) {
    struct stat st;
    if (fstat(fileno(f), &st) != 0) return -1;
    return (jlong)st.st_size;
}
#endif

} // namespace

// ---- File -------------------------------------------------------------------

File::File(const String& parent, const String& child) {
    if (parent.empty()) path_ = child;
    else if (parent[parent.size() - 1] == '/' || parent[parent.size() - 1] == '\\') path_ = parent + child;
    else path_ = parent + "/" + child;
}

bool File::exists() const {
#ifdef _WIN32
    struct _stat64 st;
#else
    struct stat st;
#endif
    return statFile(path_, &st);
}

jlong File::length() const {
#ifdef _WIN32
    struct _stat64 st;
#else
    struct stat st;
#endif
    if (!statFile(path_, &st)) return 0;
    return (jlong)st.st_size;
}

bool File::delete_() {
#ifdef _WIN32
    return _wremove(wide(path_).c_str()) == 0 || _wrmdir(wide(path_).c_str()) == 0;
#else
    return std::remove(path_.c_str()) == 0;
#endif
}

bool File::mkdir() {
#ifdef _WIN32
    return _wmkdir(wide(path_).c_str()) == 0;
#else
    return ::mkdir(path_.c_str(), 0777) == 0;
#endif
}

bool File::renameTo(const File& to) {
#ifdef _WIN32
    return _wrename(wide(path_).c_str(), wide(to.path_).c_str()) == 0;
#else
    return std::rename(path_.c_str(), to.path_.c_str()) == 0;
#endif
}

// ---- RandomAccessFile ---------------------------------------------------------

RandomAccessFile::RandomAccessFile(const Ref<File>& file, const String& mode)
    : f_(0), pos_(0), filePos_(-1), writable_(false), lastWrite_(false) {
    if (!file) throw NullPointerException("file");
    if (mode == "r") {
        f_ = openFile(file->getPath(), "rb");
    } else if (mode == "rw" || mode == "rws" || mode == "rwd") {
        writable_ = true;
        f_ = openFile(file->getPath(), "r+b");
        if (!f_) f_ = openFile(file->getPath(), "w+b");
    } else {
        throw IllegalArgumentException("Illegal mode \"" + mode + "\"");
    }
    if (!f_) throw IOException(file->getPath() + " (" + std::strerror(errno) + ")");
}

RandomAccessFile::~RandomAccessFile() {
    if (f_) std::fclose(f_);
}

void RandomAccessFile::ensureOpen() {
    if (!f_) throw IOException("Stream Closed");
}

// C streams need a seek between a write and a following read (and vice versa).
void RandomAccessFile::position() {
    if (filePos_ != pos_ || lastWrite_) {
        if (seekFile(f_, pos_) != 0) throw IOException("seek failed");
        filePos_ = pos_;
    }
}

jint RandomAccessFile::read() {
    ensureOpen();
    position();
    lastWrite_ = false;
    int c = std::fgetc(f_);
    if (c == EOF) {
        filePos_ = -1;
        if (std::ferror(f_)) { std::clearerr(f_); throw IOException("read failed"); }
        std::clearerr(f_);
        return -1;
    }
    ++pos_;
    ++filePos_;
    return c & 0xFF;
}

jint RandomAccessFile::read(const JArray<jbyte>& b, jint off, jint len) {
    ensureOpen();
    if (!b) throw NullPointerException();
    if (off < 0 || len < 0 || len > b.length() - off) throw ArrayIndexOutOfBoundsException("read");
    if (len == 0) return 0;
    position();
    lastWrite_ = false;
    size_t n = std::fread(b.data() + off, 1, (size_t)len, f_);
    if (n == 0) {
        filePos_ = -1;
        if (std::ferror(f_)) { std::clearerr(f_); throw IOException("read failed"); }
        std::clearerr(f_);
        return -1;
    }
    pos_ += (jlong)n;
    filePos_ += (jlong)n;
    return (jint)n;
}

void RandomAccessFile::write(jint b) {
    ensureOpen();
    if (!writable_) throw IOException("Bad file descriptor");
    if (seekFile(f_, pos_) != 0) throw IOException("seek failed");
    if (std::fputc(b & 0xFF, f_) == EOF) throw IOException("write failed");
    std::fflush(f_);
    ++pos_;
    filePos_ = pos_;
    lastWrite_ = true;
}

void RandomAccessFile::write(const JArray<jbyte>& b, jint off, jint len) {
    ensureOpen();
    if (!writable_) throw IOException("Bad file descriptor");
    if (!b) throw NullPointerException();
    if (off < 0 || len < 0 || len > b.length() - off) throw ArrayIndexOutOfBoundsException("write");
    if (seekFile(f_, pos_) != 0) throw IOException("seek failed");
    if (len > 0 && std::fwrite(b.data() + off, 1, (size_t)len, f_) != (size_t)len) throw IOException("write failed");
    std::fflush(f_);
    pos_ += len;
    filePos_ = pos_;
    lastWrite_ = true;
}

void RandomAccessFile::seek(jlong pos) {
    ensureOpen();
    if (pos < 0) throw IOException("Negative seek offset");
    pos_ = pos;
}

jlong RandomAccessFile::length() {
    ensureOpen();
    std::fflush(f_);
    jlong n = sizeOf(f_);
    if (n < 0) throw IOException("length failed");
    return n;
}

void RandomAccessFile::close() {
    if (f_) {
        std::fclose(f_);
        f_ = 0;
    }
}

} // namespace jvm
