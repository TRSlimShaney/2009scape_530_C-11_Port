#ifndef RT4_CACHE_H
#define RT4_CACHE_H

#include "jvm/jvm.h"

namespace rt4 {

class BufferedFile;

class Cache : public jvm::JObject {
public:
    static jvm::JArray<int8_t> buffer;
    jvm::Ref<BufferedFile> data;
    jvm::Ref<BufferedFile> index;
    int maxLen = 65000;
    int archive{};

    Cache(int archive, jvm::Ref<BufferedFile> data, jvm::Ref<BufferedFile> index, int maxLen);
    virtual ~Cache();

    jvm::String toString();
    bool write(int group, int len, jvm::JArray<int8_t> src);
    jvm::JArray<int8_t> read(int group);
    bool write(int len, int group, jvm::JArray<int8_t> src, bool overwrite);

    static void clinit();
};

} // namespace rt4

#endif
