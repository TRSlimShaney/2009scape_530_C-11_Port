#include "rt4/FileOnDisk.h"

#include "rt4/gen/JavaExternals.h"
#include <cstdio>

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

FileOnDisk::FileOnDisk(jvm::Ref<jvm::File> file, jvm::String mode, int64_t maxLength) {
    if (maxLength == -1LL) {
        maxLength = INT64_MAX;
    }
    if (maxLength <= file->length()) {
        file->delete_();
    }
    randomAccessFile = jnew<jvm::RandomAccessFile>(file, mode);
    this->file = file;
    this->maxLength = maxLength;
    offset = 0LL;
    int firstByte = randomAccessFile->read();
    if (firstByte != -1 && mode != "r") {
        randomAccessFile->seek(0LL);
        randomAccessFile->write(firstByte);
    }
    randomAccessFile->seek(0LL);
}

FileOnDisk::~FileOnDisk() {
    // Java's finalizer
    try {
        finalize();
    } catch (const jvm::Throwable&) {
    }
}

void FileOnDisk::seek(int64_t offset) {
    randomAccessFile->seek(offset);
    this->offset = offset;
}

void FileOnDisk::finalize() {
    if (randomAccessFile != nullptr) {
        std::printf("Warning! fileondisk %s not closed correctly using close(). Auto-closing instead. \n", file->toString().c_str());
        close();
    }
}

void FileOnDisk::write(jvm::JArray<int8_t> src, int len, int off) {
    if (offset + (int64_t)len > maxLength) {
        randomAccessFile->seek(maxLength + 1LL);
        randomAccessFile->write(1);
        throw jvm::EOFException();
    } else {
        randomAccessFile->write(src, off, len);
        offset += len;
    }
}

int FileOnDisk::read(int off, int len, jvm::JArray<int8_t> bytes) {
    int n = randomAccessFile->read(bytes, off, len);
    if (n > 0) {
        offset += n;
    }
    return n;
}

void FileOnDisk::close() {
    if (randomAccessFile != nullptr) {
        randomAccessFile->close();
        randomAccessFile = nullptr;
    }
}

int64_t FileOnDisk::length() {
    return randomAccessFile->length();
}

jvm::Ref<jvm::File> FileOnDisk::getFile() {
    return file;
}

} // namespace rt4
