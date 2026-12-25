#ifndef RT4_MONOCHROMEIMAGECACHE_H
#define RT4_MONOCHROMEIMAGECACHE_H

#include "jvm/jvm.h"

namespace rt4 {

template <typename T> class LinkedList;
class MonochromeImageCacheEntry;

class MonochromeImageCache : public jvm::JObject {
public:
    static JArray<int8_t> normalBrightnessLookup;
    static JArray<int> smoothstepLookup;
    static Ref<MonochromeImageCacheEntry> entry;
    int singleRow = -1;
    int size = 0;
    Ref<LinkedList<MonochromeImageCacheEntry>> recentlyUsed;
    bool invalid = false;
    int height{};
    int capacity{};
    JArray<Ref<MonochromeImageCacheEntry>> entries;
    JArray<JArray<JArray<int>>> pixels;

    MonochromeImageCache(int capacity, int height, int width);
    virtual ~MonochromeImageCache();

    static int smoothstep(int x);
    JArray<JArray<JArray<int>>> get();
    void clear();
    JArray<JArray<int>> get(int row);

    static void clinit();
};

} // namespace rt4

#endif
