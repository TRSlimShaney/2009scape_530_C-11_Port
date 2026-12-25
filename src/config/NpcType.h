#ifndef RT4_NPCTYPE_H
#define RT4_NPCTYPE_H

#include "jvm/jvm.h"

namespace rt4 {

class Node;
class AnimFrameset;
class Buffer;
template <typename T> class HashTable;
class JagString;
class Model;
class SeqType;
class SlotAnimation;

class NpcType : public jvm::JObject {
public:
    static JArray<int> slotCurrentFrames;
    static JArray<Ref<SeqType>> slotSeqTypes;
    static JArray<Ref<AnimFrameset>> slotCurrentFramesets;
    static JArray<int> slotFrameDelays;
    static JArray<int> slotDelayClocks;
    static JArray<Ref<AnimFrameset>> slotTweenFramesets;
    static JArray<int> slotTweenFrames;
    JArray<int16_t> retex_d;
    JArray<int8_t> recol_p;
    JArray<int16_t> recol_s;
    JArray<int> headmodels;
    JArray<int16_t> recol_d;
    JArray<JArray<int>> modelTransformCache;
    JArray<JArray<int>> modeloffsets;
    JArray<int16_t> retex_s;
    Ref<HashTable<Node>> params;
    int id{};
    JArray<int> modelIndices;
    JArray<int> multiNpcs;
    int idleSound = -1;
    bool interactive = true;
    int size = 1;
    bool rotationflag = true;
    int runSound = -1;
    int16_t shadowcolor2 = (int16_t)0;
    static Ref<JagString> DEFAULT_NAME;
    Ref<JagString> name;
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
    JArray<Ref<JagString>> ops;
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
    int getParam(int paramId, int defaultValue);
    Ref<Model> getBodyModel(JArray<Ref<SlotAnimation>> seqs, int tweenFrame1, int currentFrame1, int tweenFrame2, int delayClock2, int currentFrame2, Ref<SeqType> primarySeqType, int delayClock1, Ref<SeqType> secondarySeqType);
    Ref<JagString> getParam(int paramId, Ref<JagString> defaultValue);
    void decode(Ref<Buffer> buffer);
    void postDecode();
    Ref<Model> getHeadModel(Ref<SeqType> seqType, int tweenFrame, int currentFrame, int delayClock);
    void decode(int opcode, Ref<Buffer> buffer);

    static void clinit();
};

} // namespace rt4

#endif
