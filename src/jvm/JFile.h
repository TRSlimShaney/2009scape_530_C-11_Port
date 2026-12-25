// java.io.File and java.io.RandomAccessFile, as far as the client uses them.
// Paths are UTF-8; on Windows they are converted to UTF-16 for the wide C APIs.
#ifndef RT4_JVM_JFILE_H
#define RT4_JVM_JFILE_H

#include <cstdio>
#include "JArray.h"
#include "JObject.h"
#include "JString.h"
#include "jtypes.h"

namespace jvm {

class File : public JObject {
public:
    explicit File(const String& path) : path_(path) {}
    File(const String& parent, const String& child);

    const String& getPath() const { return path_; }
    String toString() const { return path_; }
    bool exists() const;
    int64_t length() const;      // 0 when missing, like Java
    bool delete_();            // File.delete()
    bool mkdir();
    bool renameTo(const File& to);  // File.renameTo(): on Windows not over a file that's there

private:
    String path_;
};

class RandomAccessFile : public JObject {
public:
    // mode "r" or "rw" ("rw" creates the file). Throws IOException (FileNotFoundException in Java).
    RandomAccessFile(const Ref<File>& file, const String& mode);
    ~RandomAccessFile();

    int read();                                       // one byte, or -1 at EOF
    int read(const JArray<int8_t>& b, int off, int len);  // bytes read, or -1 at EOF
    void write(int b);
    void write(const JArray<int8_t>& b, int off, int len);
    void seek(int64_t pos);
    int64_t length();
    void close();

private:
    void ensureOpen();
    void position();
    std::FILE* f_;
    int64_t pos_;
    int64_t filePos_;     // where the C stream is; -1 when unknown
    bool writable_;
    bool lastWrite_;
};

} // namespace jvm

#endif
