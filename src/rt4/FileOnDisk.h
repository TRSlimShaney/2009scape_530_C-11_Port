#ifndef RT4_FILEONDISK_H
#define RT4_FILEONDISK_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class FileOnDisk : public jvm::JObject {
public:
    Ref<jvm::RandomAccessFile> randomAccessFile;
    Ref<jvm::File> file;
    int64_t maxLength{};
    int64_t offset{};

    FileOnDisk(Ref<jvm::File> file, jvm::String mode, int64_t maxLength);
    virtual ~FileOnDisk();

    void seek(int64_t offset);
    void finalize();
    void write(JArray<int8_t> src, int len, int off);
    int read(int off, int len, JArray<int8_t> bytes);
    void close();
    int64_t length();
    Ref<jvm::File> getFile();
};

} // namespace rt4

#endif
