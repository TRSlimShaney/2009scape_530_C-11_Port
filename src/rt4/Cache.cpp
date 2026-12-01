// rt4/Cache.java -> C++11. Hand-ported.
#include "rt4/Cache.h"

#include "rt4/BufferedFile.h"
#include "rt4/gen/JavaExternals.h"
#include <cstdio>

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Cache -----------------------------------------------------------------

jvm::JArray<jbyte> Cache::buffer;

// client!ge.<init> (ILclient!en;Lclient!en;I)V
Cache::Cache(jint archive, jvm::Ref<BufferedFile> data, jvm::Ref<BufferedFile> index, jint maxLen) {
    this->maxLen = maxLen;
    this->index = index;
    this->archive = archive;
    this->data = data;
}

Cache::~Cache() {
}

// client!ge.toString ()Ljava/lang/String;
jvm::String Cache::toString() {
    return "Cache:" + jvm::toString(this->archive);
}

// client!ge.a (II[BB)Z
jboolean Cache::write(jint group, jint len, jvm::JArray<jbyte> src) {
    JSYNCHRONIZED(this->data->monitor);
    if (len < 0 || len > this->maxLen) {
        throw jvm::IllegalArgumentException();
    }
    jboolean success = this->write(len, group, src, true);
    if (!success) {
        success = this->write(len, group, src, false);
    }
    return success;
}

// client!ge.a (IB)[B
jvm::JArray<jbyte> Cache::read(jint group) {
    JSYNCHRONIZED(this->data->monitor);
    try {
        if (this->index->length() < (jlong)(group * 6 + 6)) {
            return nullptr;
        }
        this->index->seek(group * 6);
        this->index->read(0, buffer, 6);
        jint sector = ((buffer[3] & 0xFF) << 16) - (-((buffer[4] & 0xFF) << 8) - (buffer[5] & 0xFF));
        jint len = (buffer[2] & 0xFF) + ((buffer[1] & 0xFF) << 8) + ((buffer[0] & 0xFF) << 16);
        if (len < 0 || this->maxLen < len) {
            return nullptr;
        } else if (sector <= 0 || (jlong)sector > this->data->length() / 520LL) {
            return nullptr;
        } else {
            JArray<jbyte> result(len);
            jint bytesRead = 0;
            jint chunk = 0;
            while (bytesRead < len) {
                if (sector == 0) {
                    return nullptr;
                }
                jint chunkLen = len - bytesRead;
                this->data->seek(sector * 520);
                if (chunkLen > 512) {
                    chunkLen = 512;
                }
                this->data->read(0, buffer, chunkLen + 8);
                jint headerGroup = ((buffer[0] & 0xFF) << 8) + (buffer[1] & 0xFF);
                jint headerChunk = (buffer[3] & 0xFF) + ((buffer[2] & 0xFF) << 8);
                jint headerArchive = buffer[7] & 0xFF;
                jint nextSector = (buffer[6] & 0xFF) + ((buffer[5] & 0xFF) << 8) + ((buffer[4] & 0xFF) << 16);
                if (group != headerGroup || chunk != headerChunk || this->archive != headerArchive) {
                    return nullptr;
                }
                if (nextSector < 0 || (jlong)nextSector > this->data->length() / 520LL) {
                    return nullptr;
                }
                for (jint j = 0; j < chunkLen; j++) {
                    result[bytesRead++] = buffer[j + 8];
                }
                chunk++;
                sector = nextSector;
            }
            return result;
        }
    } catch (const jvm::IOException& ex) {
        std::fprintf(stderr, "%s\n", ex.what());  // ex.printStackTrace()
        return nullptr;
    }
}

// client!ge.a (BII[BZ)Z
jboolean Cache::write(jint len, jint group, jvm::JArray<jbyte> src, jboolean overwrite) {
    JSYNCHRONIZED(this->data->monitor);
    try {
        jint sector;
        if (overwrite) {
            if (this->index->length() < (jlong)(group * 6 + 6)) {
                return false;
            }
            this->index->seek(group * 6);
            this->index->read(0, buffer, 6);
            sector = ((buffer[3] & 0xFF) << 16) + (jvm::ishl(buffer[4], 8) & 0xFF00) + (buffer[5] & 0xFF);
            if (sector <= 0 || this->data->length() / 520LL < (jlong)sector) {
                return false;
            }
        } else {
            sector = (jint)((this->data->length() + 519LL) / 520LL);
            if (sector == 0) {
                sector = 1;
            }
        }
        buffer[0] = jvm::i2b(len >> 16);
        buffer[4] = jvm::i2b(sector >> 8);
        jint bytesWritten = 0;
        buffer[5] = jvm::i2b(sector);
        buffer[2] = jvm::i2b(len);
        buffer[3] = jvm::i2b(sector >> 16);
        jint chunk = 0;
        buffer[1] = jvm::i2b(len >> 8);
        this->index->seek(group * 6);
        this->index->write(buffer, 0, 6);
        while (true) {
            if (bytesWritten < len) {
                {  // readChunk:
                    jint nextSector = 0;
                    jint chunkLen;
                    if (overwrite) {
                        this->data->seek(sector * 520);
                        try {
                            this->data->read(0, buffer, 8);
                        } catch (const jvm::EOFException&) {
                            goto readChunkEnd;  // break readChunk
                        }
                        nextSector = ((buffer[4] & 0xFF) << 16) + ((buffer[5] & 0xFF) << 8) + (buffer[6] & 0xFF);
                        chunkLen = (buffer[1] & 0xFF) + ((buffer[0] & 0xFF) << 8);
                        jint headerArchive = buffer[7] & 0xFF;
                        jint headerChunk = (buffer[3] & 0xFF) + ((buffer[2] & 0xFF) << 8);
                        if (chunkLen != group || chunk != headerChunk || this->archive != headerArchive) {
                            return false;
                        }
                        if (nextSector < 0 || (jlong)nextSector > this->data->length() / 520LL) {
                            return false;
                        }
                    }
                    chunkLen = len - bytesWritten;
                    if (nextSector == 0) {
                        overwrite = false;
                        nextSector = (jint)((this->data->length() + 519LL) / 520LL);
                        if (nextSector == 0) {
                            nextSector++;
                        }
                        if (nextSector == sector) {
                            nextSector++;
                        }
                    }
                    buffer[7] = jvm::i2b(this->archive);
                    buffer[0] = jvm::i2b(group >> 8);
                    if (len - bytesWritten <= 512) {
                        nextSector = 0;
                    }
                    buffer[4] = jvm::i2b(nextSector >> 16);
                    if (chunkLen > 512) {
                        chunkLen = 512;
                    }
                    buffer[1] = jvm::i2b(group);
                    buffer[6] = jvm::i2b(nextSector);
                    buffer[2] = jvm::i2b(chunk >> 8);
                    buffer[3] = jvm::i2b(chunk);
                    chunk++;
                    buffer[5] = jvm::i2b(nextSector >> 8);
                    this->data->seek(sector * 520);
                    sector = nextSector;
                    this->data->write(buffer, 0, 8);
                    this->data->write(src, bytesWritten, chunkLen);
                    bytesWritten += chunkLen;
                    continue;
                }
            readChunkEnd:;
            }
            return true;
        }
    } catch (const jvm::IOException&) {
        return false;
    }
}

// static initializers, in Java's textual order
void Cache::clinit() {
    buffer = jvm::JArray<jbyte>(520);
}


} // namespace rt4
