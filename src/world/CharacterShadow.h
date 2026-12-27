#ifndef RT4_CHARACTERSHADOW_H
#define RT4_CHARACTERSHADOW_H

#include <memory>

#include "config/Animation.h"
#include "core/Object.h"

namespace rt4 {

class Client;
class Model;
class SeqType;

// The round shadow under people and animals
class CharacterShadow {
    Client& client_;

public:
    explicit CharacterShadow(Client& client);
    ~CharacterShadow();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only CharacterShadow.cpp knows

    struct Look {
        int centerColor, edgeColor;  // hue, saturation and lightness
        int centerAlpha, edgeAlpha;  // 0 is solid
        int size;                    // in tiles
    };
    struct Pose {
        Model* body;
        AnimationFrame at;  // what it does; the way it moves if it does
        int angle;
        bool isLong;     // reaches over the tile behind it
        int fineX, fineY, height;
    };

    Ref<Model> make(const Look& look, const Pose& pose);

    void clean();
    void removeOld();
    void clear();
};

} // namespace rt4

#endif
