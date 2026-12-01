// rt4/FileOnDisk.java -> C++11. Hand-ported.
#include "rt4/FileOnDisk.h"

#include "rt4/gen/JavaExternals.h"
#include <cstdio>

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- FileOnDisk ------------------------------------------------------------

// signlink!qm.<init> (Ljava/io/File;Ljava/lang/String;J)V
FileOnDisk::FileOnDisk(jvm::Ref<jvm::File> file, jvm::String mode, jlong maxLength) {
    if (maxLength == -1LL) {
        maxLength = JLONG_MAX;
    }
    if (maxLength <= file->length()) {
        file->delete_();
    }
    this->randomAccessFile = jnew<jvm::RandomAccessFile>(file, mode);
    this->file = file;
    this->maxLength = maxLength;
    this->offset = 0LL;
    jint firstByte = this->randomAccessFile->read();
    if (firstByte != -1 && mode != "r") {
        this->randomAccessFile->seek(0LL);
        this->randomAccessFile->write(firstByte);
    }
    this->randomAccessFile->seek(0LL);
}

FileOnDisk::~FileOnDisk() {
    // Java's finalizer
    try {
        this->finalize();
    } catch (const jvm::Throwable&) {
    }
}

// signlink!qm.a (BJ)V
void FileOnDisk::seek(jlong offset) {
    this->randomAccessFile->seek(offset);
    this->offset = offset;
}

// signlink!qm.finalize ()V
void FileOnDisk::finalize() {
    if (this->randomAccessFile != nullptr) {
        std::printf("Warning! fileondisk %s not closed correctly using close(). Auto-closing instead. \n", this->file->toString().c_str());
        this->close();
    }
}

// signlink!qm.a (I[BII)V
void FileOnDisk::write(jvm::JArray<jbyte> src, jint len, jint off) {
    if (this->offset + (jlong)len > this->maxLength) {
        this->randomAccessFile->seek(this->maxLength + 1LL);
        this->randomAccessFile->write(1);
        throw jvm::EOFException();
    } else {
        this->randomAccessFile->write(src, off, len);
        this->offset += len;
    }
}

// signlink!qm.a (III[B)I
jint FileOnDisk::read(jint off, jint len, jvm::JArray<jbyte> bytes) {
    jint n = this->randomAccessFile->read(bytes, off, len);
    if (n > 0) {
        this->offset += n;
    }
    return n;
}

// signlink!qm.b (I)V
void FileOnDisk::close() {
    if (this->randomAccessFile != nullptr) {
        this->randomAccessFile->close();
        this->randomAccessFile = nullptr;
    }
}

// signlink!qm.c (I)J
jlong FileOnDisk::length() {
    return this->randomAccessFile->length();
}

// signlink!qm.a (I)Ljava/io/File;
jvm::Ref<jvm::File> FileOnDisk::getFile() {
    return this->file;
}


} // namespace rt4
