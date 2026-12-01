// rt4/ColorImageCache.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/ColorImageCache.h"

#include "rt4/ColorImageCacheEntry.h"
#include "rt4/LinkedList.h"
#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ColorImageCache -------------------------------------------------------

jvm::Ref<ColorImageCacheEntry> ColorImageCache::VALID;

// client!pf.<init> (III)V
ColorImageCache::ColorImageCache(jint capacity, jint height, jint width) {
    this->recentlyUsed = jvm::jnew<LinkedList>();  // field initializer
    this->height = height;
    this->entries = jvm::JArray<jvm::Ref<ColorImageCacheEntry> >(this->height);
    this->capacity = capacity;
    this->pixels = jvm::newArray2D<jint>(this->capacity, width);
}

ColorImageCache::~ColorImageCache() {
}

// client!pf.b (I)V
void ColorImageCache::clear() {
    for (jint i = 0; i < this->capacity; i++) {
        this->pixels[i] = nullptr;
    }
    this->pixels = nullptr;
    this->entries = nullptr;
    this->recentlyUsed->clear();
    this->recentlyUsed = nullptr;
}

// client!pf.b (II)[I
jvm::JArray<jint> ColorImageCache::get(jint row) {
    if (this->height == this->capacity) {
        this->invalid = this->entries[row] == nullptr;
        this->entries[row] = ColorImageCache::VALID;
        return this->pixels[row];
    } else if (this->capacity == 1) {
        this->invalid = this->singleRow != row;
        this->singleRow = row;
        return this->pixels[0];
    } else {
        jvm::Ref<ColorImageCacheEntry> entry = this->entries[row];
        if (entry == nullptr) {
            this->invalid = true;
            if (this->size < this->capacity) {
                entry = jvm::jnew<ColorImageCacheEntry>(row, this->size);
                this->size++;
            } else {
                jvm::Ref<ColorImageCacheEntry> evicted = jvm::jcast<ColorImageCacheEntry>(this->recentlyUsed->tail());
                entry = jvm::jnew<ColorImageCacheEntry>(row, evicted->index);
                this->entries[evicted->row] = nullptr;
                evicted->unlink();
            }
            this->entries[row] = entry;
        } else {
            this->invalid = false;
        }
        this->recentlyUsed->addHead(entry);
        return this->pixels[entry->index];
    }
}

// client!pf.a (B)[[I
jvm::JArray<jvm::JArray<jint> > ColorImageCache::getAll() {
    if (this->capacity != this->height) {
        throw jvm::RuntimeException(jvm::String("Can only retrieve a full image cache"));
    }
    for (jint i = 0; i < this->capacity; i++) {
        this->entries[i] = ColorImageCache::VALID;
    }
    return this->pixels;
}

// static initializers, in Java's textual order
void ColorImageCache::clinit() {
    VALID = jvm::jnew<ColorImageCacheEntry>(0, 0);
}


} // namespace rt4
