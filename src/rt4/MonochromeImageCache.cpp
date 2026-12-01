// rt4/MonochromeImageCache.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- MonochromeImageCache --------------------------------------------------

jvm::JArray<jbyte> MonochromeImageCache::normalBrightnessLookup;
jvm::JArray<jint> MonochromeImageCache::smoothstepLookup;
jvm::Ref<MonochromeImageCacheEntry> MonochromeImageCache::entry;

// client!nd.<init> (III)V
MonochromeImageCache::MonochromeImageCache(jint capacity, jint height, jint width) {
    this->recentlyUsed = jvm::jnew<LinkedList>();  // field initializer
    this->height = height;
    this->capacity = capacity;
    this->entries = jvm::JArray<jvm::Ref<MonochromeImageCacheEntry> >(this->height);
    this->pixels = jvm::newArray3D<jint>(this->capacity, 3, width);
}

MonochromeImageCache::~MonochromeImageCache() {
}

// client!we.a (BI)I
jint MonochromeImageCache::smoothstep(jint x) {
    jint cubed = (x * ((x * x) >> 12)) >> 12;
    jint linear = x * 6 - 61440;
    jint factor = ((x * linear) >> 12) + 40960;
    return (cubed * factor) >> 12;
}

// client!nd.a (B)[[[I
jvm::JArray<jvm::JArray<jvm::JArray<jint> > > MonochromeImageCache::get() {
    if (this->height != this->capacity) {
        throw jvm::RuntimeException(jvm::String("Can only retrieve a full image cache"));
    }
    for (jint i = 0; i < this->capacity; i++) {
        this->entries[i] = MonochromeImageCache::entry;
    }
    return this->pixels;
}

// client!nd.b (B)V
void MonochromeImageCache::clear() {
    for (jint i = 0; i < this->capacity; i++) {
        this->pixels[i][0] = nullptr;
        this->pixels[i][1] = nullptr;
        this->pixels[i][2] = nullptr;
        this->pixels[i] = nullptr;
    }
    this->entries = nullptr;
    this->pixels = nullptr;
    this->recentlyUsed->clear();
    this->recentlyUsed = nullptr;
}

// client!nd.a (BI)[[I
jvm::JArray<jvm::JArray<jint> > MonochromeImageCache::get(jint row) {
    if (this->capacity == this->height) {
        this->invalid = this->entries[row] == nullptr;
        this->entries[row] = MonochromeImageCache::entry;
        return this->pixels[row];
    } else if (this->capacity == 1) {
        this->invalid = this->singleRow != row;
        this->singleRow = row;
        return this->pixels[0];
    } else {
        jvm::Ref<MonochromeImageCacheEntry> cacheEntry = this->entries[row];
        if (cacheEntry == nullptr) {
            this->invalid = true;
            if (this->size < this->capacity) {
                cacheEntry = jvm::jnew<MonochromeImageCacheEntry>(row, this->size);
                this->size++;
            } else {
                jvm::Ref<MonochromeImageCacheEntry> evicted = jvm::jcast<MonochromeImageCacheEntry>(this->recentlyUsed->tail());
                cacheEntry = jvm::jnew<MonochromeImageCacheEntry>(row, evicted->row);
                this->entries[evicted->index] = nullptr;
                evicted->unlink();
            }
            this->entries[row] = cacheEntry;
        } else {
            this->invalid = false;
        }
        this->recentlyUsed->addHead(cacheEntry);
        return this->pixels[cacheEntry->row];
    }
}

// static initializers, in Java's textual order
void MonochromeImageCache::clinit() {
    normalBrightnessLookup = jvm::JArray<jbyte>(32896);
    smoothstepLookup = jvm::JArray<jint>(4096);
    entry = jvm::jnew<MonochromeImageCacheEntry>(0, 0);
    {
        jint offset = 0;
        for (jint i = 0; i < 256; i++) {
            for (jint j = 0; j <= i; j++) {
                MonochromeImageCache::normalBrightnessLookup[offset++] = (jbyte)jvm::d2i((255.0 / std::sqrt((jdouble)((jfloat)(j * j + i * i + 65535) / 65535.0f))));
            }
        }
        for (jint i = 0; i < 4096; i++) {
            MonochromeImageCache::smoothstepLookup[i] = MonochromeImageCache::smoothstep(i);
        }
    }
}


} // namespace rt4
