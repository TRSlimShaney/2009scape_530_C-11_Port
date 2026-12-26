#ifndef RT4_NPCTYPE_H
#define RT4_NPCTYPE_H

#include <cstdint>

#include "core/Array.h"
#include "core/Text.h"
#include "config/ConfigType.h"
#include "config/ParamTable.h"

namespace rt4 {

struct AnimationFrame;
struct BodyPose;
class Buffer;
class Model;
class RawModel;

class NpcType : public ConfigType {
public:
    Array<int16_t> retex_d;
    Array<int8_t> recol_p;
    Array<int16_t> recol_s;
    Array<int> headmodels;
    Array<int16_t> recol_d;
    Array<Array<int>> modeloffsets;
    Array<int16_t> retex_s;
    ParamTable params;
    Array<int> modelIndices;
    Array<int> multiNpcs;
    int idleSound = -1;
    bool interactive = true;
    int size = 1;
    bool rotationflag = true;
    int runSound = -1;
    int16_t shadowcolor2 = (int16_t)0;
    Text name;
    int combatLevel = -1;
    bool minimapdisplay = true;
    int cursor1 = -1;
    int contrast = 0;
    int minimapmarkerobjectentry = -1;
    int resizeX = 128;
    int8_t shadowcolormodifier2 = (int8_t)(-16);
    int headicon = -1;
    int8_t loginscreenproperties = (int8_t)0;
    bool hasshadow = true;
    int16_t shadowcolor1 = (int16_t)0;
    int cursor2Op = -1;
    int hitBarId = -1;
    int ambient = 0;
    bool toprenderpriority = false;
    int rotationspeed = 32;
    Array<Text> ops;
    int walkSound = -1;
    int8_t shadowcolormodifier1 = (int8_t)(-96);
    int8_t spawndirection = (int8_t)7;
    int bastypeid = -1;
    int cursor1Op = -1;
    int soundRadius = 0;
    int resizeY = 128;
    int multiNpcVarbit = -1;
    int crawlSound = -1;
    int iconHeight = -1;
    int cursor2 = -1;
    int multiNpcVarp = -1;
    int attackCursor = -1;

    NpcType();
    virtual ~NpcType();

    Ref<NpcType> getMultiNpc();
    bool isMultiNpcValid();
    bool hasAreaSound();
    // Null as long as something isn't loaded
    Ref<Model> getBodyModel(const BodyPose& pose);
    Ref<Model> getHeadModel(const AnimationFrame& at);

protected:
    void decodeField(int field, Buffer& buffer) override;

private:
    static bool areReady(const Array<int>& models);
    void recolor(RawModel& model) const;
};

} // namespace rt4

#endif
