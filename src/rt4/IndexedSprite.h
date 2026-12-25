#ifndef RT4_INDEXEDSPRITE_H
#define RT4_INDEXEDSPRITE_H

#include "jvm/jvm.h"

namespace rt4 {

class IndexedSprite : public jvm::JObject {  // Java abstract class
public:
    int width{};
    int yOffset{};
    int innerHeight{};
    int height{};
    int innerWidth{};
    int xOffset{};

    IndexedSprite();
    virtual ~IndexedSprite();

    virtual void renderAlpha(int x, int y, int alpha) = 0;
    virtual void renderTransparent(int x, int y) = 0;
};

} // namespace rt4

#endif
