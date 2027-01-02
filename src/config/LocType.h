#ifndef RT4_LOCTYPE_H
#define RT4_LOCTYPE_H

#include <cstdint>

#include "config/ConfigType.h"
#include "config/ModelColors.h"
#include "config/ParamTable.h"
#include "config/Variants.h"
#include "core/UniqueArray.h"
#include "core/Text.h"

namespace rt4 {

class Client;
class Buffer;

// "Location": a thing of the scenery, such as a wall, a tree or a door.
class LocType : public ConfigType {
public:
    // How one stands in its tile
    enum Shape {
        WALL_STRAIGHT,
        WALL_DIAGONALCORNER,
        WALL_L,
        WALL_SQUARECORNER,
        WALLDECOR_STRAIGHT_XOFFSET,
        WALLDECOR_STRAIGHT_YOFFSET,
        WALLDECOR_DIAGONAL_XOFFSET,
        WALLDECOR_DIAGONAL_YOFFSET,
        WALLDECOR_DIAGONAL_BOTH,
        WALL_DIAGONAL,
        CENTREPIECE_STRAIGHT,
        CENTREPIECE_DIAGONAL,
        ROOF_STRAIGHT,
        ROOF_DIAGONAL_WITH_ROOFEDGE,
        ROOF_DIAGONAL,
        ROOF_L_CONCAVE,
        ROOF_L_CONVEX,
        ROOF_FLAT,
        ROOFEDGE_STRAIGHT,
        ROOFEDGE_DIAGONALCORNER,
        ROOFEDGE_L,
        ROOFEDGE_SQUARECORNER,
        GROUNDDECOR,
    };

    Text name = "null";
    Variants variants;
    ParamTable params;
    bool members = false;

    // What can be done with it
    UniqueArray<Text> ops = UniqueArray<Text>(5);
    int interactable = -1;
    int supportitems = -1;
    int cursor1Op = -1, cursor1 = -1;
    int cursor2Op = -1, cursor2 = -1;

    // The room it takes
    int width = 1, length = 1;
    int blockwalk = 2;
    bool blockrange = true;
    int blocksides = 0;
    bool breakroutefinding = false;

    // How it looks
    bool takesLastModels = false;  // of several lists in the file, while it is read: they are for when upper floors are hidden
    UniqueArray<int> models;
    // Not in the original: whether it can have a simpler model on a console (SimpleModels) when it stands like this. Only
    // what stands by itself can: not what goes on in its neighbours, in shape or light, or follows the ground.
    bool mayBeSimple(int shape) const {
        return (shape == CENTREPIECE_STRAIGHT || shape == CENTREPIECE_DIAGONAL || shape == GROUNDDECOR) && !computeVertexColors && hillskewType == 0;
    }
    // Not in the original: whether it only decorates the ground. On a console it has a light model, and in
    // SD all of a kind share it and lean with the ground below them (LeaningModel).
    bool isDecoration(int shape) const { return shape == GROUNDDECOR && interactable == 0 && blockwalk != 1 && !computeVertexColors && hillskewType <= 1; }
    UniqueArray<int> shapes;  // the one each model is for; null: all of them are for a centrepiece
    ModelColors colors;
    int resizex = 128, resizey = 128, resizez = 128;
    int xoff = 0, yoff = 0, zoff = 0;
    int walloff = 16;
    bool mirror = false;
    int ambient = 0, contrast = 0;
    bool computeVertexColors = false;
    bool castshadow = true;
    int8_t hillskewType = 0;
    int16_t hillskewAmount = -1;
    bool forcedecor = false;
    bool render = false;
    bool clipped = false;
    bool occlude = false;
    bool active = true;
    bool dynamic = false;
    int anim = -1;
    bool changes() const { return anim != -1 || variants || dynamic; }  // so that it is a Loc in the scene
    bool hasanimation = false;
    bool allowrandomizedanimation = true;

    // On the maps
    int mapfunction = -1;
    int mapscene = -1;
    bool mapSceneRotated = false;
    int mapSceneAngleOffset = 0;

    int bgsound = -1;
    int bgsoundrange = 0;
    UniqueArray<int> bgsounds;  // now and then one of these, from min to max apart
    int bgsoundmin = 0, bgsoundmax = 0;

    Ref<LocType> getVariant(Client& client) const;  // null when it isn't there now
    bool hasAreaSound(Client& client) const;
    // Both also start to load what is missing.
    bool isReady(Client& client) const;
    bool isReady(Client& client, int shape) const;
    void postDecode() override;

protected:
    void decodeField(int field, Buffer& buffer) override;

private:
    void decodeModels(Buffer& buffer, bool withShapes);
};

} // namespace rt4

#endif
