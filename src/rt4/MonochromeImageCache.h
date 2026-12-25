#ifndef RT4_MONOCHROMEIMAGECACHE_H
#define RT4_MONOCHROMEIMAGECACHE_H

#include "jvm/jvm.h"

namespace rt4 {

class LinkedList;
class MonochromeImageCacheEntry;

class MonochromeImageCache : public jvm::JObject {
public:
    static jvm::JArray<int8_t> normalBrightnessLookup;
    static jvm::JArray<int> smoothstepLookup;
    static jvm::Ref<MonochromeImageCacheEntry> entry;
    int singleRow = -1;
    int size = 0;
    jvm::Ref<LinkedList> recentlyUsed;
    bool invalid = false;
    int height{};
    int capacity{};
    jvm::JArray<jvm::Ref<MonochromeImageCacheEntry> > entries;
    jvm::JArray<jvm::JArray<jvm::JArray<int> > > pixels;

    MonochromeImageCache(int capacity, int height, int width);
    virtual ~MonochromeImageCache();

    static int smoothstep(int x);
    jvm::JArray<jvm::JArray<jvm::JArray<int> > > get();
    void clear();
    jvm::JArray<jvm::JArray<int> > get(int row);

    static void clinit();
};

} // namespace rt4

#endif
