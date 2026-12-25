#include "rt4/MonochromeImageCache.h"

#include <cmath>

#include "rt4/LinkedList.h"
#include "rt4/MonochromeImageCacheEntry.h"
#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<int8_t> MonochromeImageCache::normalBrightnessLookup;
jvm::JArray<int> MonochromeImageCache::smoothstepLookup;
jvm::Ref<MonochromeImageCacheEntry> MonochromeImageCache::entry;

MonochromeImageCache::MonochromeImageCache(int capacity, int height, int width) {
    recentlyUsed = jvm::jnew<LinkedList>();
    this->height = height;
    this->capacity = capacity;
    entries = jvm::JArray<jvm::Ref<MonochromeImageCacheEntry> >(this->height);
    pixels = jvm::newArray3D<int>(this->capacity, 3, width);
}

MonochromeImageCache::~MonochromeImageCache() {
}

int MonochromeImageCache::smoothstep(int x) {
    int cubed = (x * ((x * x) >> 12)) >> 12;
    int linear = x * 6 - 61440;
    int factor = ((x * linear) >> 12) + 40960;
    return (cubed * factor) >> 12;
}

jvm::JArray<jvm::JArray<jvm::JArray<int> > > MonochromeImageCache::get() {
    if (height != capacity) {
        throw jvm::RuntimeException(jvm::String("Can only retrieve a full image cache"));
    }
    for (int i = 0; i < capacity; i++) {
        entries[i] = entry;
    }
    return pixels;
}

void MonochromeImageCache::clear() {
    for (int i = 0; i < capacity; i++) {
        pixels[i][0] = nullptr;
        pixels[i][1] = nullptr;
        pixels[i][2] = nullptr;
        pixels[i] = nullptr;
    }
    entries = nullptr;
    pixels = nullptr;
    recentlyUsed->clear();
    recentlyUsed = nullptr;
}

jvm::JArray<jvm::JArray<int> > MonochromeImageCache::get(int row) {
    if (capacity == height) {
        invalid = entries[row] == nullptr;
        entries[row] = entry;
        return pixels[row];
    } else if (capacity == 1) {
        invalid = singleRow != row;
        singleRow = row;
        return pixels[0];
    } else {
        jvm::Ref<MonochromeImageCacheEntry> cacheEntry = entries[row];
        if (cacheEntry == nullptr) {
            invalid = true;
            if (size < capacity) {
                cacheEntry = jvm::jnew<MonochromeImageCacheEntry>(row, size);
                size++;
            } else {
                jvm::Ref<MonochromeImageCacheEntry> evicted = jvm::jcast<MonochromeImageCacheEntry>(recentlyUsed->tail());
                cacheEntry = jvm::jnew<MonochromeImageCacheEntry>(row, evicted->row);
                entries[evicted->index] = nullptr;
                evicted->unlink();
            }
            entries[row] = cacheEntry;
        } else {
            invalid = false;
        }
        recentlyUsed->addHead(cacheEntry);
        return pixels[cacheEntry->row];
    }
}

// static initializers, in Java's textual order
void MonochromeImageCache::clinit() {
    normalBrightnessLookup = jvm::JArray<int8_t>(32896);
    smoothstepLookup = jvm::JArray<int>(4096);
    entry = jvm::jnew<MonochromeImageCacheEntry>(0, 0);
    {
        int offset = 0;
        for (int i = 0; i < 256; i++) {
            for (int j = 0; j <= i; j++) {
                MonochromeImageCache::normalBrightnessLookup[offset++] = (int8_t)jvm::d2i((255.0 / std::sqrt((double)((float)(j * j + i * i + 65535) / 65535.0f))));
            }
        }
        for (int i = 0; i < 4096; i++) {
            MonochromeImageCache::smoothstepLookup[i] = smoothstep(i);
        }
    }
}

} // namespace rt4
