#ifndef RT4_COLORIMAGECACHE_H
#define RT4_COLORIMAGECACHE_H

#include "jvm/jvm.h"

namespace rt4 {

class ColorImageCacheEntry;
class LinkedList;

class ColorImageCache : public jvm::JObject {
public:
    static jvm::Ref<ColorImageCacheEntry> VALID;
    int size = 0;
    int singleRow = -1;
    jvm::Ref<LinkedList> recentlyUsed;
    bool invalid = false;
    int height{};
    jvm::JArray<jvm::Ref<ColorImageCacheEntry> > entries;
    int capacity{};
    jvm::JArray<jvm::JArray<int> > pixels;

    ColorImageCache(int capacity, int height, int width);
    virtual ~ColorImageCache();

    void clear();
    jvm::JArray<int> get(int row);
    jvm::JArray<jvm::JArray<int> > getAll();

    static void clinit();
};

} // namespace rt4

#endif
