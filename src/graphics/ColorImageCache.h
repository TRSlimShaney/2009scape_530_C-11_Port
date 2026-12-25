#ifndef RT4_COLORIMAGECACHE_H
#define RT4_COLORIMAGECACHE_H

#include "jvm/jvm.h"

namespace rt4 {

class ColorImageCacheEntry;
template <typename T> class LinkedList;

class ColorImageCache : public jvm::JObject {
public:
    static Ref<ColorImageCacheEntry> VALID;
    int size = 0;
    int singleRow = -1;
    Ref<LinkedList<ColorImageCacheEntry>> recentlyUsed;
    bool invalid = false;
    int height{};
    JArray<Ref<ColorImageCacheEntry>> entries;
    int capacity{};
    JArray<JArray<int>> pixels;

    ColorImageCache(int capacity, int height, int width);
    virtual ~ColorImageCache();

    void clear();
    JArray<int> get(int row);
    JArray<JArray<int>> getAll();

    static void clinit();
};

} // namespace rt4

#endif
