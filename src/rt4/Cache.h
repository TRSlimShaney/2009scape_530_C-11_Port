#ifndef RT4_CACHE_H
#define RT4_CACHE_H

#include "jvm/jvm.h"

namespace rt4 {

class BufferedFile;

class Cache : public jvm::JObject {
public:
    static JArray<int8_t> buffer;
    Ref<BufferedFile> data;
    Ref<BufferedFile> index;
    int maxLen = 65000;
    int archive{};

    Cache(int archive, Ref<BufferedFile> data, Ref<BufferedFile> index, int maxLen);
    virtual ~Cache();

    jvm::String toString();
    bool write(int group, int len, JArray<int8_t> src);
    JArray<int8_t> read(int group);
    bool write(int len, int group, JArray<int8_t> src, bool overwrite);

    static void clinit();
};

} // namespace rt4

#endif
