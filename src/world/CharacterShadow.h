#ifndef RT4_CHARACTERSHADOW_H
#define RT4_CHARACTERSHADOW_H

#include "core/Object.h"

namespace rt4 {

class Model;
class SeqType;

// The round shadow under people and animals
class CharacterShadow {
public:
    struct Look {
        int centerColor, edgeColor;  // hue, saturation and lightness
        int centerAlpha, edgeAlpha;  // 0 is solid
        int size;                    // in tiles
    };
    struct Pose {
        Model* body;
        SeqType* seq;    // may be null
        int frame;       // of it
        int angle;
        bool isLong;     // reaches over the tile behind it
        int fineX, fineY, height;
    };

    static Ref<Model> make(const Look& look, const Pose& pose);

    static void clean();
    static void removeOld();
    static void clear();
};

} // namespace rt4

#endif
