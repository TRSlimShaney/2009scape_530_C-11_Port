#include "graphics/MonochromeImageCache.h"

#include <cmath>

#include "core/LinkedList.h"
#include "core/Node.h"
#include "graphics/MonochromeImageCacheEntry.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Array<int8_t> MonochromeImageCache::normalBrightnessLookup = Array<int8_t>(32896);
Array<int> MonochromeImageCache::smoothstepLookup = Array<int>(4096);
Ref<MonochromeImageCacheEntry> MonochromeImageCache::entry;

MonochromeImageCache::MonochromeImageCache(int capacity, int height, int width) {
    recentlyUsed = makeRef<LinkedList<MonochromeImageCacheEntry>>();
    this->height = height;
    this->capacity = capacity;
    entries = Array<Ref<MonochromeImageCacheEntry>>(this->height);
    pixels = newArray3D<int>(this->capacity, 3, width);
}

MonochromeImageCache::~MonochromeImageCache() = default;

int MonochromeImageCache::smoothstep(int x) {
    int cubed = (x * ((x * x) >> 12)) >> 12;
    int linear = x * 6 - 61440;
    int factor = ((x * linear) >> 12) + 40960;
    return (cubed * factor) >> 12;
}

Array<Array<Array<int>>> MonochromeImageCache::get() {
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

Array<Array<int>> MonochromeImageCache::get(int row) {
    if (capacity == height) {
        invalid = entries[row] == nullptr;
        entries[row] = entry;
        return pixels[row];
    } else if (capacity == 1) {
        invalid = singleRow != row;
        singleRow = row;
        return pixels[0];
    } else {
        Ref<MonochromeImageCacheEntry> cacheEntry = entries[row];
        if (cacheEntry == nullptr) {
            invalid = true;
            if (size < capacity) {
                cacheEntry = makeRef<MonochromeImageCacheEntry>(row, size);
                size++;
            } else {
                Ref<MonochromeImageCacheEntry> evicted = recentlyUsed->tail();
                cacheEntry = makeRef<MonochromeImageCacheEntry>(row, evicted->row);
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

void MonochromeImageCache::clinit() {
    entry = makeRef<MonochromeImageCacheEntry>(0, 0);
    {
        int offset = 0;
        for (int i = 0; i < 256; i++) {
            for (int j = 0; j <= i; j++) {
                MonochromeImageCache::normalBrightnessLookup[offset++] = (int8_t)truncToInt(255.0 / std::sqrt((double)((float)(j * j + i * i + 65535) / 65535.0f)));
            }
        }
        for (int i = 0; i < 4096; i++) {
            MonochromeImageCache::smoothstepLookup[i] = smoothstep(i);
        }
    }
}

} // namespace rt4
