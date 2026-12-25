#ifndef RT4_MONOCHROMEIMAGECACHE_H
#define RT4_MONOCHROMEIMAGECACHE_H

#include "jvm/jvm.h"

namespace rt4 {

template <typename T> class LinkedList;
class MonochromeImageCacheEntry;

class MonochromeImageCache : public Object {
public:
    static Array<int8_t> normalBrightnessLookup;
    static Array<int> smoothstepLookup;
    static Ref<MonochromeImageCacheEntry> entry;
    int singleRow = -1;
    int size = 0;
    Ref<LinkedList<MonochromeImageCacheEntry>> recentlyUsed;
    bool invalid = false;
    int height{};
    int capacity{};
    Array<Ref<MonochromeImageCacheEntry>> entries;
    Array<Array<Array<int>>> pixels;

    MonochromeImageCache(int capacity, int height, int width);
    virtual ~MonochromeImageCache();

    static int smoothstep(int x);
    Array<Array<Array<int>>> get();
    void clear();
    Array<Array<int>> get(int row);

    static void clinit();
};

} // namespace rt4

#endif
