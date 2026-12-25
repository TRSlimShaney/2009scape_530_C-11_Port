#ifndef RT4_COLORIMAGECACHE_H
#define RT4_COLORIMAGECACHE_H

#include "jvm/jvm.h"

namespace rt4 {

class ColorImageCacheEntry;
template <typename T> class LinkedList;

class ColorImageCache : public Object {
public:
    static Ref<ColorImageCacheEntry> VALID;
    int size = 0;
    int singleRow = -1;
    Ref<LinkedList<ColorImageCacheEntry>> recentlyUsed;
    bool invalid = false;
    int height{};
    Array<Ref<ColorImageCacheEntry>> entries;
    int capacity{};
    Array<Array<int>> pixels;

    ColorImageCache(int capacity, int height, int width);
    virtual ~ColorImageCache();

    void clear();
    Array<int> get(int row);
    Array<Array<int>> getAll();

    static void clinit();
};

} // namespace rt4

#endif
