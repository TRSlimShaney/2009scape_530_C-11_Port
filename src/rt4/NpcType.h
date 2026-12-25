#ifndef RT4_NPCTYPE_H
#define RT4_NPCTYPE_H

#include "jvm/jvm.h"

namespace rt4 {

class AnimFrameset;
class Buffer;
class HashTable;
class JagString;
class Model;
class SeqType;
class SlotAnimation;

class NpcType : public jvm::JObject {
public:
    static jvm::JArray<int> slotCurrentFrames;
    static jvm::JArray<jvm::Ref<SeqType> > slotSeqTypes;
    static jvm::JArray<jvm::Ref<AnimFrameset> > slotCurrentFramesets;
    static jvm::JArray<int> slotFrameDelays;
    static jvm::JArray<int> slotDelayClocks;
    static jvm::JArray<jvm::Ref<AnimFrameset> > slotTweenFramesets;
    static jvm::JArray<int> slotTweenFrames;
    jvm::JArray<int16_t> retex_d;
    jvm::JArray<int8_t> recol_p;
    jvm::JArray<int16_t> recol_s;
    jvm::JArray<int> headmodels;
    jvm::JArray<int16_t> recol_d;
    jvm::JArray<jvm::JArray<int> > modelTransformCache;
    jvm::JArray<jvm::JArray<int> > modeloffsets;
    jvm::JArray<int16_t> retex_s;
    jvm::Ref<HashTable> params;
    int id{};
    jvm::JArray<int> modelIndices;
    jvm::JArray<int> multiNpcs;
    int idleSound = -1;
    bool interactive = true;
    int size = 1;
    bool rotationflag = true;
    int runSound = -1;
    int16_t shadowcolor2 = (int16_t)0;
    static jvm::Ref<JagString> DEFAULT_NAME;
    jvm::Ref<JagString> name;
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
    jvm::JArray<jvm::Ref<JagString> > ops;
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

    jvm::Ref<NpcType> getMultiNpc();
    bool isMultiNpcValid();
    bool hasAreaSound();
    int getParam(int paramId, int defaultValue);
    jvm::Ref<Model> getBodyModel(jvm::JArray<jvm::Ref<SlotAnimation> > seqs, int tweenFrame1, int currentFrame1, int tweenFrame2, int delayClock2, int currentFrame2, jvm::Ref<SeqType> primarySeqType, int delayClock1, jvm::Ref<SeqType> secondarySeqType);
    jvm::Ref<JagString> getParam(int paramId, jvm::Ref<JagString> defaultValue);
    void decode(jvm::Ref<Buffer> buffer);
    void postDecode();
    jvm::Ref<Model> getHeadModel(jvm::Ref<SeqType> seqType, int tweenFrame, int currentFrame, int delayClock);
    void decode(int opcode, jvm::Ref<Buffer> buffer);

    static void clinit();
};

} // namespace rt4

#endif
