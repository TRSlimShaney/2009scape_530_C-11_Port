#ifndef RT4_PLAYERAPPEARANCE_H
#define RT4_PLAYERAPPEARANCE_H

#include "jvm/jvm.h"
#include "core/ObjectCache.h"

namespace rt4 {

class AnimFrameset;
class Model;
class SeqType;
class SlotAnimation;

class PlayerAppearance : public Object {
public:
    static Array<Array<int16_t>> GAME0_DESTINATION_BODY_COLORS;
    static Array<Array<int16_t>> GAME0_DESTINATION_SKIN_COLORS;
    static Array<int16_t> GAME0_SOURCE_SKIN_COLORS;
    static Array<int16_t> GAME0_SOURCE_BODY_COLORS;
    static Array<int16_t> GAME1_SOURCE_SKIN_COLORS;
    static Array<int16_t> GAME1_SOURCE_BODY_COLORS;
    static Array<Array<int16_t>> GAME1_DESTINATION_SKIN_COLORS;
    static Array<Array<int16_t>> GAME1_DESTINATION_BODY_COLORS;
    static Array<int> BASE_PART_MAP;
    static Array<Ref<SeqType>> slotSeqTypes;
    static Array<int> slotTweenFrames;
    static ObjectCache<Ref<Model>> bodyModels;
    static ObjectCache<Ref<Model>> headModels;
    static Array<int> MALE_FEATURES;
    static Ref<PlayerAppearance> DEFAULT;
    static Array<int> FEMALE_FEATURES;
    static Array<Ref<AnimFrameset>> slotCurrentFramesets;
    static Array<int> slotFrameDelays;
    static Array<Ref<AnimFrameset>> slotTweenFramesets;
    static Array<int> slotDelayClocks;
    static Array<int> slotCurrentFrames;
    static Array<Array<int16_t>> destinationBodyColors;
    static Array<Array<int16_t>> destinationSkinColors;
    static Array<int16_t> sourceBodyColors;
    static Array<int16_t> sourceSkinColors;
    int npcId{};
    int64_t prevChecksum{};
    Array<int> identikit;
    int basId{};
    int64_t checksum{};
    Array<int> colors;
    Array<Array<int>> modelTransformCache;
    bool gender{};

    static void clean();
    static void removeOld();
    static void clear();
    static int getModelCacheSize();
    Ref<Model> getPartialHeadModel(int animFrame, int hairId, int jawId, int nextFrame, Ref<SeqType> seqType, int delayDelta, int beardId);
    void updateChecksum();
    void setGender(bool female);
    void set(Array<int> colors, int npcId, bool female, Array<int> identikit, int basId);
    void setColor(int i, int color);
    int getAppearanceHash();
    void setIdentikit(int featureIndex, int identikit);
    Ref<Model> getBodyModel(Array<Ref<SlotAnimation>> slotAnims, int seqNextFrame, Ref<SeqType> movementSeq, Ref<SeqType> seq, int movementDelayClock, int seqTweenFrame, int seqDelayClock, int seqFrame, int movementFrame);
    Ref<Model> getHeadModel(int frame, Ref<SeqType> seqType, int nextFrame, int delayDelta);

    static void clinit();
};

} // namespace rt4

#endif
