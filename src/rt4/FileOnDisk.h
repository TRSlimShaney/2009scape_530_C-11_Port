#ifndef RT4_FILEONDISK_H
#define RT4_FILEONDISK_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class FileOnDisk : public jvm::JObject {
public:
    jvm::Ref<jvm::RandomAccessFile> randomAccessFile;
    jvm::Ref<jvm::File> file;
    int64_t maxLength{};
    int64_t offset{};

    FileOnDisk(jvm::Ref<jvm::File> file, jvm::String mode, int64_t maxLength);
    virtual ~FileOnDisk();

    void seek(int64_t offset);
    void finalize();
    void write(jvm::JArray<int8_t> src, int len, int off);
    int read(int off, int len, jvm::JArray<int8_t> bytes);
    void close();
    int64_t length();
    jvm::Ref<jvm::File> getFile();
};

} // namespace rt4

#endif
