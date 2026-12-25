#ifndef RT4_PATHFINDER_H
#define RT4_PATHFINDER_H

#include "jvm/jvm.h"

namespace rt4 {

class CollisionMap;

class PathFinder : public jvm::JObject {
public:
    static jvm::JArray<jvm::Ref<CollisionMap> > collisionMaps;
    static jvm::JArray<jvm::JArray<int> > parents;
    static jvm::JArray<jvm::JArray<int> > costs;
    static jvm::JArray<int> queueX;
    static jvm::JArray<int> queueY;
    static int approximateDestination;

    PathFinder();
    virtual ~PathFinder();

    static bool findPath(int srcY, int locAngle, int locSizeY, bool approx, int blockAccessFlags, int destX, int locSizeX, int locShape, int moveType, int destY, int srcX);
    static bool findPath2(int locSizeX, int locShape, int blockAccessFlags, int srcY, int destY, bool approx, int locSizeY, int locAngle, int destX, int moveType, int srcX);
    static bool findPathN(int destX, int blockAccessFlags, int srcX, int destY, int moveType, int locSizeY, int locAngle, bool approx, int locShape, int srcY, int locSizeX);
    static bool findPath1(int destY, int locSizeX, int moveType, int locAngle, int entitySize, int destX, int locShape, int blockAccessFlags, int srcX, int locSizeY, bool approx, int srcY);
    static bool findPathToLoc(int64_t key, int destY, int destX);

    static void clinit();
};

} // namespace rt4

#endif
