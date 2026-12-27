#include "config/LocType.h"

#include "client/Client.h"
#include <algorithm>

#include "cache/Js5.h"
#include "config/LocTypeList.h"
#include "core/Buffer.h"
#include "world/SceneGraph.h"

namespace rt4 {

namespace {

bool isModelReady(Client& client, int model) { return client.locTypes.modelsArchive->isFileReady(model & 0xFFFF, 0); }

} // namespace

bool LocType::isReady(Client& client) const {
    bool isReady = true;
    for (int i = 0; !models.empty() && i < models.length(); i++) isReady &= isModelReady(client, models.at(i));
    return isReady;
}

bool LocType::isReady(Client& client, int shape) const {
    if (shapes.empty()) return shape != CENTREPIECE_STRAIGHT || isReady(client);
    const int* const own = std::find(shapes.begin(), shapes.end(), shape);
    return own == shapes.end() || isModelReady(client, models.at((int)(own - shapes.begin())));
}

Ref<LocType> LocType::getVariant(Client& client) const {
    const int variant = variants.current(client);
    return variant == -1 ? Ref<LocType>() : client.locTypes.get(variant);
}

bool LocType::hasAreaSound(Client& client) const {
    const auto hasSound = [](const LocType& type) { return type.bgsound != -1 || !type.bgsounds.empty(); };
    if (!variants) return hasSound(*this);
    return std::any_of(variants.ids.begin(), variants.ids.end(), [&](int id) { return id != -1 && hasSound(*client.locTypes.get(id)); });
}

void LocType::postDecode() {
    if (interactable == -1) {
        const bool isCentrepiece = !models.empty() && (shapes.empty() || shapes[0] == CENTREPIECE_STRAIGHT);
        const bool hasOp = std::any_of(ops.begin(), ops.end(), [](const Text& op) { return op != nullptr; });
        interactable = isCentrepiece || hasOp ? 1 : 0;
    }
    if (supportitems == -1) supportitems = blockwalk == 0 ? 0 : 1;
}

// There can be two lists of models: the second is for a game that hides the levels above.
void LocType::decodeModels(Buffer& buffer, bool withShapes) {
    const int count = buffer.g1();
    if (count == 0) return;
    if (!models.empty() && !takesLastModels) {
        buffer.offset += count * (withShapes ? 3 : 2);
        return;
    }
    models = UniqueArray<int>(count);
    shapes = withShapes ? UniqueArray<int>(count) : UniqueArray<int>();
    for (int i = 0; i < count; i++) {
        models.at(i) = buffer.g2();
        if (withShapes) shapes[i] = buffer.g1();
    }
}

void LocType::decodeField(int field, Buffer& buffer) {
    if (field >= 30 && field < 35) {
        ops.at(field - 30) = readOp(buffer);
        return;
    }
    if (colors.decodeField(field, buffer)) return;
    switch (field) {
        case 1: decodeModels(buffer, true); break;
        case 2: name = buffer.gjstr(); break;
        case 5: decodeModels(buffer, false); break;
        case 14: width = buffer.g1(); break;
        case 15: length = buffer.g1(); break;
        case 17:
            blockwalk = 0;
            blockrange = false;
            break;
        case 18: blockrange = false; break;
        case 19: interactable = buffer.g1(); break;
        case 21: hillskewType = 1; break;
        case 22: computeVertexColors = true; break;
        case 23: occlude = true; break;
        case 24: anim = buffer.g2OrNone(); break;
        case 27: blockwalk = 1; break;
        case 28: walloff = buffer.g1(); break;
        case 29: ambient = buffer.g1b(); break;
        case 39: contrast = buffer.g1b() * 5; break;
        case 60: mapfunction = buffer.g2(); break;
        case 62: mirror = true; break;
        case 64: active = false; break;
        case 65: resizex = buffer.g2(); break;
        case 66: resizey = buffer.g2(); break;
        case 67: resizez = buffer.g2(); break;
        case 69: blocksides = buffer.g1(); break;
        case 70: xoff = buffer.g2b(); break;
        case 71: yoff = buffer.g2b(); break;
        case 72: zoff = buffer.g2b(); break;
        case 73: forcedecor = true; break;
        case 74: breakroutefinding = true; break;
        case 75: supportitems = buffer.g1(); break;
        case 77: case 92: variants.decode(buffer, field == 92); break;
        case 78:
            bgsound = buffer.g2();
            bgsoundrange = buffer.g1();
            break;
        case 79:
            bgsoundmin = buffer.g2();
            bgsoundmax = buffer.g2();
            bgsoundrange = buffer.g1();
            bgsounds = buffer.g2s(buffer.g1());
            break;
        case 81:
            hillskewType = 2;
            hillskewAmount = (int16_t)(buffer.g1() * 256);
            break;
        case 82: render = true; break;
        case 88: castshadow = false; break;
        case 89: allowrandomizedanimation = false; break;
        case 90: clipped = true; break;
        case 91: members = true; break;
        case 93:
            hillskewType = 3;
            hillskewAmount = (int16_t)buffer.g2();
            break;
        case 94: hillskewType = 4; break;
        case 95: hillskewType = 5; break;
        case 96: hasanimation = true; break;
        case 97: mapSceneRotated = true; break;
        case 98: dynamic = true; break;
        case 99:
            cursor1Op = buffer.g1();
            cursor1 = buffer.g2();
            break;
        case 100:
            cursor2Op = buffer.g1();
            cursor2 = buffer.g2();
            break;
        case 101: mapSceneAngleOffset = buffer.g1(); break;
        case 102: mapscene = buffer.g2(); break;
        case 249: params.decode(buffer); break;
    }
}

} // namespace rt4
