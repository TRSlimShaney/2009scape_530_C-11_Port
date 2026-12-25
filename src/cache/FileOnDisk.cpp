#include "cache/FileOnDisk.h"

#include <cerrno>
#include <cstring>

#include "core/Files.h"

namespace rt4 {

FileOnDisk::FileOnDisk(const std::string& path, Mode mode, int64_t maxLength)
    : path_(path), file_(nullptr), maxLength_(maxLength), length_(0), position_(0), writing_(false) {
    if (mode == READ) {
        file_ = files::open(path, "rb");
    } else {
        if (files::length(path) >= maxLength) files::remove(path);
        file_ = files::open(path, "r+b");
        if (file_ == nullptr) file_ = files::open(path, "w+b");
    }
    if (file_ == nullptr) throw jvm::IOException(path + " (" + std::strerror(errno) + ")");
    std::setvbuf(file_, nullptr, _IOFBF, 8192);
    length_ = files::length(file_);
}

FileOnDisk::~FileOnDisk() {
    close();
}

void FileOnDisk::close() {
    if (file_ != nullptr) std::fclose(file_);
    file_ = nullptr;
}

void FileOnDisk::moveTo(int64_t position, bool writing) {
    if (file_ == nullptr) throw jvm::IOException(path_ + " is closed");
    if ((position != position_ || writing != writing_) && !files::seek(file_, position)) {
        position_ = -1;
        throw jvm::IOException("Can't go to " + std::to_string(position) + " in " + path_);
    }
    position_ = position;
    writing_ = writing;
}

int FileOnDisk::read(int64_t position, void* to, int length) {
    moveTo(position, false);
    const int got = (int)std::fread(to, 1, (size_t)length, file_);
    position_ += got;
    if (got < length) {
        const bool failed = std::ferror(file_) != 0;
        std::clearerr(file_);
        position_ = -1;
        if (failed) throw jvm::IOException("Can't read " + path_);
    }
    return got;
}

void FileOnDisk::readFully(int64_t position, void* to, int length) {
    if (read(position, to, length) < length) throw jvm::EOFException();
}

void FileOnDisk::write(int64_t position, const void* from, int length) {
    if (position + length > maxLength_) {
        // makes it too long on purpose: it is started afresh the next time
        moveTo(maxLength_ + 1, true);
        std::fputc(1, file_);
        std::fflush(file_);
        position_ = -1;
        throw jvm::EOFException();
    }
    moveTo(position, true);
    if (std::fwrite(from, 1, (size_t)length, file_) != (size_t)length || std::fflush(file_) != 0) {
        position_ = -1;
        throw jvm::IOException("Can't write " + path_);
    }
    position_ += length;
    if (length_ < position_) length_ = position_;
}

} // namespace rt4
