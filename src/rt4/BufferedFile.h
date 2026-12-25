#ifndef RT4_BUFFEREDFILE_H
#define RT4_BUFFEREDFILE_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class FileOnDisk;

class BufferedFile : public jvm::JObject {
public:
    int64_t physicalPosition{};
    int readLen{};
    int64_t writePosition = INT64_C(-1);
    int writeLen = 0;
    int64_t readPosition = INT64_C(-1);
    jvm::Ref<FileOnDisk> file;
    int64_t physicalLength{};
    int64_t virtualLength{};
    jvm::JArray<int8_t> writeBuffer;
    jvm::JArray<int8_t> readBuffer;
    int64_t virtualPosition{};

    BufferedFile(jvm::Ref<FileOnDisk> file, int readBufferSize, int writeBufferSize);
    jvm::Monitor monitor;  // Cache synchronizes on its data file

    virtual ~BufferedFile();

    void flush();
    int64_t length();
    jvm::Ref<jvm::File> getFile();
    void read(int off, jvm::JArray<int8_t> b, int len);
    void close();
    void fill();
    void read(jvm::JArray<int8_t> b);
    void write(jvm::JArray<int8_t> b, int off, int len);
    void seek(int64_t offset);
};

} // namespace rt4

#endif
