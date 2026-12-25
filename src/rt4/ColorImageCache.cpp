#include "rt4/ColorImageCache.h"

#include "rt4/ColorImageCacheEntry.h"
#include "rt4/LinkedList.h"
#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<ColorImageCacheEntry> ColorImageCache::VALID;

ColorImageCache::ColorImageCache(int capacity, int height, int width) {
    recentlyUsed = jvm::jnew<LinkedList>();
    this->height = height;
    entries = jvm::JArray<jvm::Ref<ColorImageCacheEntry> >(this->height);
    this->capacity = capacity;
    pixels = jvm::newArray2D<int>(this->capacity, width);
}

ColorImageCache::~ColorImageCache() {
}

void ColorImageCache::clear() {
    for (int i = 0; i < capacity; i++) {
        pixels[i] = nullptr;
    }
    pixels = nullptr;
    entries = nullptr;
    recentlyUsed->clear();
    recentlyUsed = nullptr;
}

jvm::JArray<int> ColorImageCache::get(int row) {
    if (height == capacity) {
        invalid = entries[row] == nullptr;
        entries[row] = VALID;
        return pixels[row];
    } else if (capacity == 1) {
        invalid = singleRow != row;
        singleRow = row;
        return pixels[0];
    } else {
        jvm::Ref<ColorImageCacheEntry> entry = entries[row];
        if (entry == nullptr) {
            invalid = true;
            if (size < capacity) {
                entry = jvm::jnew<ColorImageCacheEntry>(row, size);
                size++;
            } else {
                jvm::Ref<ColorImageCacheEntry> evicted = jvm::jcast<ColorImageCacheEntry>(recentlyUsed->tail());
                entry = jvm::jnew<ColorImageCacheEntry>(row, evicted->index);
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

jvm::JArray<jvm::JArray<int> > ColorImageCache::getAll() {
    if (capacity != height) {
        throw jvm::RuntimeException(jvm::String("Can only retrieve a full image cache"));
    }
    for (int i = 0; i < capacity; i++) {
        entries[i] = VALID;
    }
    return pixels;
}

// static initializers, in Java's textual order
void ColorImageCache::clinit() {
    VALID = jvm::jnew<ColorImageCacheEntry>(0, 0);
}

} // namespace rt4
