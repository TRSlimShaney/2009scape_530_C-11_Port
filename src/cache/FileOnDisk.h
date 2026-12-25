#ifndef RT4_FILEONDISK_H
#define RT4_FILEONDISK_H

#include <cstdint>
#include <cstdio>
#include <mutex>
#include <string>

#include "jvm/jvm.h"

namespace rt4 {

// An open file, read and written at any place. What goes wrong is thrown as an IOException.
class FileOnDisk : public jvm::JObject {
public:
    enum Mode { READ, READ_WRITE };  // the second makes the file if there is none

    // A file that has reached the maximum length is started afresh.
    FileOnDisk(const std::string& path, Mode mode, int64_t maxLength = INT64_MAX);
    ~FileOnDisk();
    FileOnDisk(const FileOnDisk&) = delete;
    FileOnDisk& operator=(const FileOnDisk&) = delete;

    int64_t length() const { return length_; }
    int read(int64_t position, void* to, int length);         // how much there was, up to the length
    void readFully(int64_t position, void* to, int length);   // all of it, or it is an error
    void write(int64_t position, const void* from, int length);
    void close();

    // For those who need several reads or writes to belong together.
    std::mutex mutex;

private:
    void moveTo(int64_t position, bool writing);

    std::string path_;
    std::FILE* file_;
    int64_t maxLength_;
    int64_t length_;
    int64_t position_;  // of the stream, or -1 if unknown
    bool writing_;      // what the stream did last: it must seek between a read and a write
};

} // namespace rt4

#endif
