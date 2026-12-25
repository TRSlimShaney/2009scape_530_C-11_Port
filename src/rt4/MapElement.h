#ifndef RT4_MAPELEMENT_H
#define RT4_MAPELEMENT_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class MapElement : public Node {
public:
    int mapX{};
    int id{};
    int mapY{};

    MapElement();
    virtual ~MapElement();

};

} // namespace rt4

#endif
