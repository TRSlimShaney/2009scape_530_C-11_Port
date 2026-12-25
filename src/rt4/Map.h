#ifndef RT4_MAP_H
#define RT4_MAP_H

#include "jvm/jvm.h"
#include "rt4/SecondaryNode.h"

namespace rt4 {

class Buffer;
class JagString;
class LinkedList;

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
    jvm::Ref<JagString> group;
    jvm::Ref<JagString> name;
    int originX{};
    jvm::Ref<LinkedList> chunks;

    Map(jvm::Ref<JagString> group, jvm::Ref<JagString> name, int originX, int originY, int backgroundColor, bool valid, int defaultZoom);
    virtual ~Map();

    static jvm::Ref<Map> create(jvm::Ref<Buffer> buffer);
    bool containsDisplayCoordinate(int displayY, int displayX);
    void computeBounds();
};

} // namespace rt4

#endif
