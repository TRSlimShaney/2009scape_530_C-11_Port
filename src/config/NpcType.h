#ifndef RT4_NPCTYPE_H
#define RT4_NPCTYPE_H

#include <cstdint>

#include "config/ConfigType.h"
#include "config/ModelColors.h"
#include "config/ParamTable.h"
#include "config/Variants.h"
#include "core/UniqueArray.h"
#include "core/Text.h"

namespace rt4 {

class Client;
struct AnimationFrame;
struct BodyPose;
class Buffer;
class Model;

class NpcType : public ConfigType {
public:
    Text name = "null";
    Variants variants;
    ParamTable params;
    int size = 1;
    int combatLevel = -1;

    // What can be done with it
    UniqueArray<Text> ops = UniqueArray<Text>(5);
    bool interactive = true;
    int cursor1Op = -1, cursor1 = -1;
    int cursor2Op = -1, cursor2 = -1;
    int attackCursor = -1;

    // How it looks
    UniqueArray<int> models;
    UniqueArray<UniqueArray<int>> modelOffsets;
    UniqueArray<int> headModels;
    ModelColors colors;
    int resizeX = 128, resizeY = 128;
    int ambient = 0, contrast = 0;
    int bastypeid = -1;
    bool toprenderpriority = false;
    bool hasshadow = true;
    int16_t shadowcolor1 = 0, shadowcolor2 = 0;
    int8_t shadowcolormodifier1 = -96, shadowcolormodifier2 = -16;
    int headicon = -1;
    int hitBarId = -1;
    int iconHeight = -1;
    bool minimapdisplay = true;
    int minimapmarkerobjectentry = -1;

    // How it moves
    bool rotationflag = true;
    int rotationspeed = 32;
    int8_t spawndirection = 7;
    int8_t loginscreenproperties = 0;

    int idleSound = -1, crawlSound = -1, walkSound = -1, runSound = -1;
    int soundRadius = 0;

    Ref<NpcType> getVariant(Client& client) const;  // null when it isn't there now
    bool isThere(Client& client) const { return !variants || variants.current(client) != -1; }
    bool hasAreaSound(Client& client) const;
    // Null as long as something isn't loaded
    Ref<Model> getBodyModel(Client& client, const BodyPose& pose);
    Ref<Model> getHeadModel(Client& client, const AnimationFrame& at);

protected:
    void decodeField(int field, Buffer& buffer) override;
};

} // namespace rt4

#endif
