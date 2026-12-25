#ifndef RT4_MAP_H
#define RT4_MAP_H

#include "jvm/jvm.h"
#include "core/SecondaryNode.h"

namespace rt4 {

class MapChunk;
class Buffer;
class JagString;
template <typename T> class LinkedList;

class Map : public SecondaryNode {
public:
    int displayMinZ = 0;
    int backgroundColor = -1;
    int displayMinX = 12800;
    int displayMaxZ = 0;
    int displayMaxX = 12800;
    bool valid = true;
    int defaultZoom = -1;
    int originY{};
    Ref<JagString> group;
    Ref<JagString> name;
    int originX{};
    Ref<LinkedList<MapChunk>> chunks;

    Map(Ref<JagString> group, Ref<JagString> name, int originX, int originY, int backgroundColor, bool valid, int defaultZoom);
    virtual ~Map();

    static Ref<Map> create(Ref<Buffer> buffer);
    bool containsDisplayCoordinate(int displayY, int displayX);
    void computeBounds();
};

} // namespace rt4

#endif
