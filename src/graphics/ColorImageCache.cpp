#include "graphics/ColorImageCache.h"

#include "core/LinkedList.h"
#include "core/Node.h"
#include "graphics/ColorImageCacheEntry.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<ColorImageCacheEntry> ColorImageCache::VALID;

ColorImageCache::ColorImageCache(int capacity, int height, int width) {
    recentlyUsed = makeRef<LinkedList<ColorImageCacheEntry>>();
    this->height = height;
    entries = Array<Ref<ColorImageCacheEntry>>(this->height);
    this->capacity = capacity;
    pixels = newArray2D<int>(this->capacity, width);
}

ColorImageCache::~ColorImageCache() = default;

void ColorImageCache::clear() {
    for (int i = 0; i < capacity; i++) {
        pixels[i] = nullptr;
    }
    pixels = nullptr;
    entries = nullptr;
    recentlyUsed->clear();
    recentlyUsed = nullptr;
}

Array<int> ColorImageCache::get(int row) {
    if (height == capacity) {
        invalid = entries[row] == nullptr;
        entries[row] = VALID;
        return pixels[row];
    } else if (capacity == 1) {
        invalid = singleRow != row;
        singleRow = row;
        return pixels[0];
    } else {
        Ref<ColorImageCacheEntry> entry = entries[row];
        if (entry == nullptr) {
            invalid = true;
            if (size < capacity) {
                entry = makeRef<ColorImageCacheEntry>(row, size);
                size++;
            } else {
                Ref<ColorImageCacheEntry> evicted = recentlyUsed->tail();
                entry = makeRef<ColorImageCacheEntry>(row, evicted->index);
                entries[evicted->row] = nullptr;
                evicted->unlink();
            }
            entries[row] = entry;
        } else {
            invalid = false;
        }
        recentlyUsed->addHead(entry);
        return pixels[entry->index];
    }
}

Array<Array<int>> ColorImageCache::getAll() {
    if (capacity != height) {
        throw jvm::RuntimeException(jvm::String("Can only retrieve a full image cache"));
    }
    for (int i = 0; i < capacity; i++) {
        entries[i] = VALID;
    }
    return pixels;
}

void ColorImageCache::clinit() {
    VALID = makeRef<ColorImageCacheEntry>(0, 0);
}

} // namespace rt4
