#include "rt4/Cache.h"

#include "rt4/BufferedFile.h"
#include "rt4/gen/JavaExternals.h"
#include <cstdio>

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<int8_t> Cache::buffer;

Cache::Cache(int archive, jvm::Ref<BufferedFile> data, jvm::Ref<BufferedFile> index, int maxLen) {
    this->maxLen = maxLen;
    this->index = index;
    this->archive = archive;
    this->data = data;
}

Cache::~Cache() {
}

jvm::String Cache::toString() {
    return "Cache:" + jvm::toString(archive);
}

bool Cache::write(int group, int len, jvm::JArray<int8_t> src) {
    JSYNCHRONIZED(data->monitor);
    if (len < 0 || len > maxLen) {
        throw jvm::IllegalArgumentException();
    }
    bool success = write(len, group, src, true);
    if (!success) {
        success = write(len, group, src, false);
    }
    return success;
}

jvm::JArray<int8_t> Cache::read(int group) {
    JSYNCHRONIZED(data->monitor);
    try {
        if (index->length() < (int64_t)(group * 6 + 6)) {
            return nullptr;
        }
        index->seek(group * 6);
        index->read(0, buffer, 6);
        int sector = ((buffer[3] & 0xFF) << 16) - (-((buffer[4] & 0xFF) << 8) - (buffer[5] & 0xFF));
        int len = (buffer[2] & 0xFF) + ((buffer[1] & 0xFF) << 8) + ((buffer[0] & 0xFF) << 16);
        if (len < 0 || maxLen < len) {
            return nullptr;
        } else if (sector <= 0 || (int64_t)sector > data->length() / 520LL) {
            return nullptr;
        } else {
            JArray<int8_t> result(len);
            int bytesRead = 0;
            int chunk = 0;
            while (bytesRead < len) {
                if (sector == 0) {
                    return nullptr;
                }
                int chunkLen = len - bytesRead;
                data->seek(sector * 520);
                if (chunkLen > 512) {
                    chunkLen = 512;
                }
                data->read(0, buffer, chunkLen + 8);
                int headerGroup = ((buffer[0] & 0xFF) << 8) + (buffer[1] & 0xFF);
                int headerChunk = (buffer[3] & 0xFF) + ((buffer[2] & 0xFF) << 8);
                int headerArchive = buffer[7] & 0xFF;
                int nextSector = (buffer[6] & 0xFF) + ((buffer[5] & 0xFF) << 8) + ((buffer[4] & 0xFF) << 16);
                if (group != headerGroup || chunk != headerChunk || archive != headerArchive) {
                    return nullptr;
                }
                if (nextSector < 0 || (int64_t)nextSector > data->length() / 520LL) {
                    return nullptr;
                }
                for (int j = 0; j < chunkLen; j++) {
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

bool Cache::write(int len, int group, jvm::JArray<int8_t> src, bool overwrite) {
    JSYNCHRONIZED(data->monitor);
    try {
        int sector;
        if (overwrite) {
            if (index->length() < (int64_t)(group * 6 + 6)) {
                return false;
            }
            index->seek(group * 6);
            index->read(0, buffer, 6);
            sector = ((buffer[3] & 0xFF) << 16) + (jvm::ishl(buffer[4], 8) & 0xFF00) + (buffer[5] & 0xFF);
            if (sector <= 0 || data->length() / 520LL < (int64_t)sector) {
                return false;
            }
        } else {
            sector = (int)((data->length() + 519LL) / 520LL);
            if (sector == 0) {
                sector = 1;
            }
        }
        buffer[0] = jvm::i2b(len >> 16);
        buffer[4] = jvm::i2b(sector >> 8);
        int bytesWritten = 0;
        buffer[5] = jvm::i2b(sector);
        buffer[2] = jvm::i2b(len);
        buffer[3] = jvm::i2b(sector >> 16);
        int chunk = 0;
        buffer[1] = jvm::i2b(len >> 8);
        index->seek(group * 6);
        index->write(buffer, 0, 6);
        while (true) {
            if (bytesWritten < len) {
                {  // readChunk:
                    int nextSector = 0;
                    int chunkLen;
                    if (overwrite) {
                        data->seek(sector * 520);
                        try {
                            data->read(0, buffer, 8);
                        } catch (const jvm::EOFException&) {
                            goto readChunkEnd;  // break readChunk
                        }
                        nextSector = ((buffer[4] & 0xFF) << 16) + ((buffer[5] & 0xFF) << 8) + (buffer[6] & 0xFF);
                        chunkLen = (buffer[1] & 0xFF) + ((buffer[0] & 0xFF) << 8);
                        int headerArchive = buffer[7] & 0xFF;
                        int headerChunk = (buffer[3] & 0xFF) + ((buffer[2] & 0xFF) << 8);
                        if (chunkLen != group || chunk != headerChunk || archive != headerArchive) {
                            return false;
                        }
                        if (nextSector < 0 || (int64_t)nextSector > data->length() / 520LL) {
                            return false;
                        }
                    }
                    chunkLen = len - bytesWritten;
                    if (nextSector == 0) {
                        overwrite = false;
                        nextSector = (int)((data->length() + 519LL) / 520LL);
                        if (nextSector == 0) {
                            nextSector++;
                        }
                        if (nextSector == sector) {
                            nextSector++;
                        }
                    }
                    buffer[7] = jvm::i2b(archive);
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
                    data->seek(sector * 520);
                    sector = nextSector;
                    data->write(buffer, 0, 8);
                    data->write(src, bytesWritten, chunkLen);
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
    buffer = jvm::JArray<int8_t>(520);
}

} // namespace rt4
