#include "rt4/BufferedFile.h"

#include "rt4/FileOnDisk.h"
#include "rt4/JagString.h"
#include "rt4/gen/JavaExternals.h"
#include <cstdio>

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

BufferedFile::BufferedFile(jvm::Ref<FileOnDisk> file, int readBufferSize, int writeBufferSize) {
    this->file = file;
    virtualLength = physicalLength = file->length();
    writeBuffer = JArray<int8_t>(writeBufferSize);
    readBuffer = JArray<int8_t>(readBufferSize);
    virtualPosition = 0LL;
}

BufferedFile::~BufferedFile() {
}

void BufferedFile::flush() {
    if (writePosition == -1LL) {
        return;
    }
    if (writePosition != physicalPosition) {
        file->seek(writePosition);
        physicalPosition = writePosition;
    }
    file->write(writeBuffer, writeLen, 0);
    int64_t start = -1LL;
    if (readPosition <= writePosition && readPosition + (int64_t)readLen > writePosition) {
        start = writePosition;
    } else if (writePosition <= readPosition && readPosition < writePosition + (int64_t)writeLen) {
        start = readPosition;
    }
    physicalPosition += writeLen;
    if (physicalLength < physicalPosition) {
        physicalLength = physicalPosition;
    }
    int64_t end = -1LL;
    if (readPosition < writePosition + (int64_t)writeLen && (int64_t)readLen + readPosition >= (int64_t)writeLen + writePosition) {
        end = writePosition + (int64_t)writeLen;
    } else if (readPosition + (int64_t)readLen > writePosition && (int64_t)writeLen + writePosition >= (int64_t)readLen + readPosition) {
        end = (int64_t)readLen + readPosition;
    }
    if (start > -1LL && end > start) {
        int copyLen = (int)(end - start);
        JagString::copy(writeBuffer, (int)(start - writePosition), readBuffer, (int)(start - readPosition), copyLen);
    }
    writeLen = 0;
    writePosition = -1LL;
}

int64_t BufferedFile::length() {
    return virtualLength;
}

jvm::Ref<jvm::File> BufferedFile::getFile() {
    return file->getFile();
}

void BufferedFile::read(int off, jvm::JArray<int8_t> b, int len) {
    try {
        if (len > b.length()) {
            throw jvm::ArrayIndexOutOfBoundsException(jvm::toString(len - b.length()));
        }
        if (writePosition != -1LL && virtualPosition >= writePosition && (int64_t)writeLen + writePosition >= (int64_t)len + virtualPosition) {
            JagString::copy(writeBuffer, (int)(virtualPosition - writePosition), b, 0, len);
            virtualPosition += len;
            return;
        }
        int64_t originalPosition = virtualPosition;
        int originalLen = len;
        int n;
        if (readPosition <= virtualPosition && readPosition + (int64_t)readLen > virtualPosition) {
            n = (int)((int64_t)readLen + readPosition - virtualPosition);
            if (n > len) {
                n = len;
            }
            JagString::copy(readBuffer, (int)(virtualPosition - readPosition), b, 0, n);
            off = n;
            len -= n;
            virtualPosition += n;
        }
        if (readBuffer.length() < len) {
            file->seek(virtualPosition);
            physicalPosition = virtualPosition;
            while (len > 0) {
                n = file->read(off, len, b);
                if (n == -1) {
                    break;
                }
                physicalPosition += n;
                len -= n;
                off += n;
                virtualPosition += n;
            }
        } else if (len > 0) {
            fill();
            n = len;
            if (len > readLen) {
                n = readLen;
            }
            JagString::copy(readBuffer, 0, b, off, n);
            len -= n;
            off += n;
            virtualPosition += n;
        }
        if (writePosition != -1LL) {
            if (virtualPosition < writePosition && len > 0) {
                n = (int)(writePosition - virtualPosition) + off;
                if (off + len < n) {
                    n = off + len;
                }
                while (off < n) {
                    b[off++] = 0;
                    virtualPosition++;
                    len--;
                }
            }
            int64_t end = -1LL;
            int64_t start = -1LL;
            if ((int64_t)writeLen + writePosition > originalPosition && (int64_t)originalLen + originalPosition >= (int64_t)writeLen + writePosition) {
                start = (int64_t)writeLen + writePosition;
            } else if (writePosition < (int64_t)originalLen + originalPosition && (int64_t)writeLen + writePosition >= (int64_t)originalLen + originalPosition) {
                start = (int64_t)originalLen + originalPosition;
            }
            if (originalPosition <= writePosition && originalPosition + (int64_t)originalLen > writePosition) {
                end = writePosition;
            } else if (originalPosition >= writePosition && originalPosition < (int64_t)writeLen + writePosition) {
                end = originalPosition;
            }
            if (end > -1LL && start > end) {
                int copyLen = (int)(start - end);
                JagString::copy(writeBuffer, (int)(end - writePosition), b, (int)(end - originalPosition), copyLen);
                if (virtualPosition < start) {
                    len = (int)((int64_t)len + virtualPosition - start);
                    virtualPosition = start;
                }
            }
        }
    } catch (const jvm::IOException& ex) {
        std::fprintf(stderr, "%s\n", ex.what());  // ex.printStackTrace()
        physicalPosition = -1LL;
        throw;
    }
    if (len > 0) {
        throw jvm::EOFException();
    }
}

void BufferedFile::close() {
    flush();
    file->close();
}

void BufferedFile::fill() {
    readLen = 0;
    if (physicalPosition != virtualPosition) {
        file->seek(virtualPosition);
        physicalPosition = virtualPosition;
    }
    readPosition = virtualPosition;
    while (readBuffer.length() > readLen) {
        int len = readBuffer.length() - readLen;
        if (len > 200000000) {
            len = 200000000;
        }
        int n = file->read(readLen, len, readBuffer);
        if (n == -1) {
            break;
        }
        physicalPosition += n;
        readLen += n;
    }
}

void BufferedFile::read(jvm::JArray<int8_t> b) {
    read(0, b, b.length());
}

void BufferedFile::write(jvm::JArray<int8_t> b, int off, int len) {
    try {
        if (virtualLength < (int64_t)len + virtualPosition) {
            virtualLength = (int64_t)len + virtualPosition;
        }
        if (writePosition != -1LL && (writePosition > virtualPosition || virtualPosition > (int64_t)writeLen + writePosition)) {
            flush();
        }
        if (writePosition != -1LL && (int64_t)writeBuffer.length() + writePosition < (int64_t)len + virtualPosition) {
            int n = (int)((int64_t)writeBuffer.length() + writePosition - virtualPosition);
            len -= n;
            JagString::copy(b, off, writeBuffer, (int)(virtualPosition - writePosition), n);
            virtualPosition += n;
            writeLen = writeBuffer.length();
            flush();
            off += n;
        }
        if (writeBuffer.length() < len) {
            if (virtualPosition != physicalPosition) {
                file->seek(virtualPosition);
                physicalPosition = virtualPosition;
            }
            file->write(b, len, off);
            int64_t start = -1LL;
            if (readPosition <= virtualPosition && (int64_t)readLen + readPosition > virtualPosition) {
                start = virtualPosition;
            } else if (virtualPosition <= readPosition && (int64_t)len + virtualPosition > readPosition) {
                start = readPosition;
            }
            physicalPosition += len;
            int64_t end = -1LL;
            if (physicalLength < physicalPosition) {
                physicalLength = physicalPosition;
            }
            if (virtualPosition + (int64_t)len > readPosition && virtualPosition + (int64_t)len <= readPosition - -((int64_t)readLen)) {
                end = (int64_t)len + virtualPosition;
            } else if (readPosition + (int64_t)readLen > virtualPosition && virtualPosition + (int64_t)len >= (int64_t)readLen + readPosition) {
                end = (int64_t)readLen + readPosition;
            }
            if (start > -1LL && end > start) {
                int copyLen = (int)(end - start);
                JagString::copy(b, (int)(start + (int64_t)off - virtualPosition), readBuffer, (int)(start - readPosition), copyLen);
            }
            virtualPosition += len;
        } else if (len > 0) {
            if (writePosition == -1LL) {
                writePosition = virtualPosition;
            }
            JagString::copy(b, off, writeBuffer, (int)(virtualPosition - writePosition), len);
            virtualPosition += len;
            if ((int64_t)writeLen < virtualPosition - writePosition) {
                writeLen = (int)(virtualPosition - writePosition);
            }
        }
    } catch (const jvm::IOException& ex) {
        std::fprintf(stderr, "%s\n", ex.what());  // ex.printStackTrace()
        physicalPosition = -1LL;
        throw;
    }
}

void BufferedFile::seek(int64_t offset) {
    if (offset < 0LL) {
        throw jvm::IOException("Invalid seek to " + jvm::toString(offset) + " in file " + getFile()->toString());
    }
    virtualPosition = offset;
}

} // namespace rt4
