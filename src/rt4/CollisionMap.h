#ifndef RT4_COLLISIONMAP_H
#define RT4_COLLISIONMAP_H

#include "jvm/jvm.h"

namespace rt4 {

class CollisionMap : public jvm::JObject {
public:
    int length{};
    int yOffset{};
    int xOffset{};
    int width{};
    jvm::JArray<jvm::JArray<int> > flags;

    CollisionMap(int width, int length);
    virtual ~CollisionMap();

    void unflagWall(int angle, bool blockProjectiles, int startY, int shape, int startX);
    void flagWall(int angle, int shape, bool blocksProjectiles, int startY, int startX);
    bool isInsideRect(int srcWidth, int destWidth, int destX, int destHeight, int srcY, int destY, int srcHeight, int srcX);
    bool isAtWall(int srcY, int destX, int destY, int srcX, int destType, int size, int destAngle);
    void flagScenery(int startX, bool blocksProjectiles, int startY, int sizeX, int sizeY);
    void flag(int flags, int x, int y);
    bool isAtWallDecor(int srcY, int destType, int srcX, int destY, int size, int destAngle, int destX);
    bool isOutsideRect(int destX, int destY, int destWidth, int destBlockedSides, int destHeight, int srcX, int srcY, int srcWidth, int srcHeight);
    void clear();
    void flagTile(int startY, int startX);
    bool isInsideOrOutsideRect(int destX, int y, int x, int size, int destWidth, int destBlockedSides, int destY, int destLength);
    void unflagGroundDecor(int startY, int startX);
    bool isPathClear(int srcY, int destX, int destY, int srcX);
    void unflag(int y, int x, int flags);
    void unflagScenery(int startX, int width, bool blockProjectiles, int angle, int length, int startY);
    void flagGroundDecor(int startX, int startY);
};

} // namespace rt4

#endif
