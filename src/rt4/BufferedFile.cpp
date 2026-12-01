// rt4/BufferedFile.java -> C++11. Hand-ported.
#include "rt4/BufferedFile.h"

#include "rt4/FileOnDisk.h"
#include "rt4/JagString.h"
#include "rt4/gen/JavaExternals.h"
#include <cstdio>

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- BufferedFile ----------------------------------------------------------

// client!en.<init> (Lsignlink!qm;II)V
BufferedFile::BufferedFile(jvm::Ref<FileOnDisk> file, jint readBufferSize, jint writeBufferSize) {
    this->file = file;
    this->virtualLength = this->physicalLength = file->length();
    this->writeBuffer = JArray<jbyte>(writeBufferSize);
    this->readBuffer = JArray<jbyte>(readBufferSize);
    this->virtualPosition = 0LL;
}

BufferedFile::~BufferedFile() {
}

// client!en.a (B)V
void BufferedFile::flush() {
    if (this->writePosition == -1LL) {
        return;
    }
    if (this->writePosition != this->physicalPosition) {
        this->file->seek(this->writePosition);
        this->physicalPosition = this->writePosition;
    }
    this->file->write(this->writeBuffer, this->writeLen, 0);
    jlong start = -1LL;
    if (this->readPosition <= this->writePosition && this->readPosition + (jlong)this->readLen > this->writePosition) {
        start = this->writePosition;
    } else if (this->writePosition <= this->readPosition && this->readPosition < this->writePosition + (jlong)this->writeLen) {
        start = this->readPosition;
    }
    this->physicalPosition += this->writeLen;
    if (this->physicalLength < this->physicalPosition) {
        this->physicalLength = this->physicalPosition;
    }
    jlong end = -1LL;
    if (this->readPosition < this->writePosition + (jlong)this->writeLen && (jlong)this->readLen + this->readPosition >= (jlong)this->writeLen + this->writePosition) {
        end = this->writePosition + (jlong)this->writeLen;
    } else if (this->readPosition + (jlong)this->readLen > this->writePosition && (jlong)this->writeLen + this->writePosition >= (jlong)this->readLen + this->readPosition) {
        end = (jlong)this->readLen + this->readPosition;
    }
    if (start > -1LL && end > start) {
        jint copyLen = (jint)(end - start);
        JagString::copy(this->writeBuffer, (jint)(start - this->writePosition), this->readBuffer, (jint)(start - this->readPosition), copyLen);
    }
    this->writeLen = 0;
    this->writePosition = -1LL;
}

// client!en.a (I)J
jlong BufferedFile::length() {
    return this->virtualLength;
}

// client!en.b (I)Ljava/io/File;
jvm::Ref<jvm::File> BufferedFile::getFile() {
    return this->file->getFile();
}

// client!en.a (I[BII)V
void BufferedFile::read(jint off, jvm::JArray<jbyte> b, jint len) {
    try {
        if (len > b.length()) {
            throw jvm::ArrayIndexOutOfBoundsException(jvm::toString(len - b.length()));
        }
        if (this->writePosition != -1LL && this->virtualPosition >= this->writePosition && (jlong)this->writeLen + this->writePosition >= (jlong)len + this->virtualPosition) {
            JagString::copy(this->writeBuffer, (jint)(this->virtualPosition - this->writePosition), b, 0, len);
            this->virtualPosition += len;
            return;
        }
        jlong originalPosition = this->virtualPosition;
        jint originalLen = len;
        jint n;
        if (this->readPosition <= this->virtualPosition && this->readPosition + (jlong)this->readLen > this->virtualPosition) {
            n = (jint)((jlong)this->readLen + this->readPosition - this->virtualPosition);
            if (n > len) {
                n = len;
            }
            JagString::copy(this->readBuffer, (jint)(this->virtualPosition - this->readPosition), b, 0, n);
            off = n;
            len -= n;
            this->virtualPosition += n;
        }
        if (this->readBuffer.length() < len) {
            this->file->seek(this->virtualPosition);
            this->physicalPosition = this->virtualPosition;
            while (len > 0) {
                n = this->file->read(off, len, b);
                if (n == -1) {
                    break;
                }
                this->physicalPosition += n;
                len -= n;
                off += n;
                this->virtualPosition += n;
            }
        } else if (len > 0) {
            this->fill();
            n = len;
            if (len > this->readLen) {
                n = this->readLen;
            }
            JagString::copy(this->readBuffer, 0, b, off, n);
            len -= n;
            off += n;
            this->virtualPosition += n;
        }
        if (this->writePosition != -1LL) {
            if (this->virtualPosition < this->writePosition && len > 0) {
                n = (jint)(this->writePosition - this->virtualPosition) + off;
                if (off + len < n) {
                    n = off + len;
                }
                while (off < n) {
                    b[off++] = 0;
                    this->virtualPosition++;
                    len--;
                }
            }
            jlong end = -1LL;
            jlong start = -1LL;
            if ((jlong)this->writeLen + this->writePosition > originalPosition && (jlong)originalLen + originalPosition >= (jlong)this->writeLen + this->writePosition) {
                start = (jlong)this->writeLen + this->writePosition;
            } else if (this->writePosition < (jlong)originalLen + originalPosition && (jlong)this->writeLen + this->writePosition >= (jlong)originalLen + originalPosition) {
                start = (jlong)originalLen + originalPosition;
            }
            if (originalPosition <= this->writePosition && originalPosition + (jlong)originalLen > this->writePosition) {
                end = this->writePosition;
            } else if (originalPosition >= this->writePosition && originalPosition < (jlong)this->writeLen + this->writePosition) {
                end = originalPosition;
            }
            if (end > -1LL && start > end) {
                jint copyLen = (jint)(start - end);
                JagString::copy(this->writeBuffer, (jint)(end - this->writePosition), b, (jint)(end - originalPosition), copyLen);
                if (this->virtualPosition < start) {
                    len = (jint)((jlong)len + this->virtualPosition - start);
                    this->virtualPosition = start;
                }
            }
        }
    } catch (const jvm::IOException& ex) {
        std::fprintf(stderr, "%s\n", ex.what());  // ex.printStackTrace()
        this->physicalPosition = -1LL;
        throw;
    }
    if (len > 0) {
        throw jvm::EOFException();
    }
}

// client!en.b (Z)V
void BufferedFile::close() {
    this->flush();
    this->file->close();
}

// client!en.c (I)V
void BufferedFile::fill() {
    this->readLen = 0;
    if (this->physicalPosition != this->virtualPosition) {
        this->file->seek(this->virtualPosition);
        this->physicalPosition = this->virtualPosition;
    }
    this->readPosition = this->virtualPosition;
    while (this->readBuffer.length() > this->readLen) {
        jint len = this->readBuffer.length() - this->readLen;
        if (len > 200000000) {
            len = 200000000;
        }
        jint n = this->file->read(this->readLen, len, this->readBuffer);
        if (n == -1) {
            break;
        }
        this->physicalPosition += n;
        this->readLen += n;
    }
}

// client!en.a (Z[B)V
void BufferedFile::read(jvm::JArray<jbyte> b) {
    this->read(0, b, b.length());
}

// client!en.a ([BIII)V
void BufferedFile::write(jvm::JArray<jbyte> b, jint off, jint len) {
    try {
        if (this->virtualLength < (jlong)len + this->virtualPosition) {
            this->virtualLength = (jlong)len + this->virtualPosition;
        }
        if (this->writePosition != -1LL && (this->writePosition > this->virtualPosition || this->virtualPosition > (jlong)this->writeLen + this->writePosition)) {
            this->flush();
        }
        if (this->writePosition != -1LL && (jlong)this->writeBuffer.length() + this->writePosition < (jlong)len + this->virtualPosition) {
            jint n = (jint)((jlong)this->writeBuffer.length() + this->writePosition - this->virtualPosition);
            len -= n;
            JagString::copy(b, off, this->writeBuffer, (jint)(this->virtualPosition - this->writePosition), n);
            this->virtualPosition += n;
            this->writeLen = this->writeBuffer.length();
            this->flush();
            off += n;
        }
        if (this->writeBuffer.length() < len) {
            if (this->virtualPosition != this->physicalPosition) {
                this->file->seek(this->virtualPosition);
                this->physicalPosition = this->virtualPosition;
            }
            this->file->write(b, len, off);
            jlong start = -1LL;
            if (this->readPosition <= this->virtualPosition && (jlong)this->readLen + this->readPosition > this->virtualPosition) {
                start = this->virtualPosition;
            } else if (this->virtualPosition <= this->readPosition && (jlong)len + this->virtualPosition > this->readPosition) {
                start = this->readPosition;
            }
            this->physicalPosition += len;
            jlong end = -1LL;
            if (this->physicalLength < this->physicalPosition) {
                this->physicalLength = this->physicalPosition;
            }
            if (this->virtualPosition + (jlong)len > this->readPosition && this->virtualPosition + (jlong)len <= this->readPosition - -((jlong)this->readLen)) {
                end = (jlong)len + this->virtualPosition;
            } else if (this->readPosition + (jlong)this->readLen > this->virtualPosition && this->virtualPosition + (jlong)len >= (jlong)this->readLen + this->readPosition) {
                end = (jlong)this->readLen + this->readPosition;
            }
            if (start > -1LL && end > start) {
                jint copyLen = (jint)(end - start);
                JagString::copy(b, (jint)(start + (jlong)off - this->virtualPosition), this->readBuffer, (jint)(start - this->readPosition), copyLen);
            }
            this->virtualPosition += len;
        } else if (len > 0) {
            if (this->writePosition == -1LL) {
                this->writePosition = this->virtualPosition;
            }
            JagString::copy(b, off, this->writeBuffer, (jint)(this->virtualPosition - this->writePosition), len);
            this->virtualPosition += len;
            if ((jlong)this->writeLen < this->virtualPosition - this->writePosition) {
                this->writeLen = (jint)(this->virtualPosition - this->writePosition);
            }
        }
    } catch (const jvm::IOException& ex) {
        std::fprintf(stderr, "%s\n", ex.what());  // ex.printStackTrace()
        this->physicalPosition = -1LL;
        throw;
    }
}

// client!en.a (IJ)V
void BufferedFile::seek(jlong offset) {
    if (offset < 0LL) {
        throw jvm::IOException("Invalid seek to " + jvm::toString(offset) + " in file " + this->getFile()->toString());
    }
    this->virtualPosition = offset;
}


} // namespace rt4
