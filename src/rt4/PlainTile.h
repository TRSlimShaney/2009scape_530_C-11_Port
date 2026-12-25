#ifndef RT4_PLAINTILE_H
#define RT4_PLAINTILE_H

#include "jvm/jvm.h"

namespace rt4 {

class PlainTile : public jvm::JObject {
public:
    bool flat = true;
    int colorSE{};
    int colorNE{};
    int colorSW{};
    int flatColor{};
    int colorNW{};
    int textureId{};

    PlainTile(int colorSW, int colorSE, int colorNE, int colorNW, int textureId, int flatColor, bool flat);
    virtual ~PlainTile();

};

} // namespace rt4

#endif
