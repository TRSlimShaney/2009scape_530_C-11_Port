#ifndef RT4_PLAYERAPPEARANCE_H
#define RT4_PLAYERAPPEARANCE_H

#include "jvm/jvm.h"

namespace rt4 {

class AnimFrameset;
class Model;
class SeqType;
class SlotAnimation;
class SoftLruHashTable;

class PlayerAppearance : public jvm::JObject {
public:
    static jvm::JArray<jvm::JArray<int16_t> > GAME0_DESTINATION_BODY_COLORS;
    static jvm::JArray<jvm::JArray<int16_t> > GAME0_DESTINATION_SKIN_COLORS;
    static jvm::JArray<int16_t> GAME0_SOURCE_SKIN_COLORS;
    static jvm::JArray<int16_t> GAME0_SOURCE_BODY_COLORS;
    static jvm::JArray<int16_t> GAME1_SOURCE_SKIN_COLORS;
    static jvm::JArray<int16_t> GAME1_SOURCE_BODY_COLORS;
    static jvm::JArray<jvm::JArray<int16_t> > GAME1_DESTINATION_SKIN_COLORS;
    static jvm::JArray<jvm::JArray<int16_t> > GAME1_DESTINATION_BODY_COLORS;
    static jvm::JArray<int> BASE_PART_MAP;
    static jvm::JArray<jvm::Ref<SeqType> > slotSeqTypes;
    static jvm::JArray<int> slotTweenFrames;
    static jvm::Ref<SoftLruHashTable> bodyModels;
    static jvm::Ref<SoftLruHashTable> headModels;
    static jvm::JArray<int> MALE_FEATURES;
    static jvm::Ref<PlayerAppearance> DEFAULT;
    static jvm::JArray<int> FEMALE_FEATURES;
    static jvm::JArray<jvm::Ref<AnimFrameset> > slotCurrentFramesets;
    static jvm::JArray<int> slotFrameDelays;
    static jvm::JArray<jvm::Ref<AnimFrameset> > slotTweenFramesets;
    static jvm::JArray<int> slotDelayClocks;
    static jvm::JArray<int> slotCurrentFrames;
    static jvm::JArray<jvm::JArray<int16_t> > destinationBodyColors;
    static jvm::JArray<jvm::JArray<int16_t> > destinationSkinColors;
    static jvm::JArray<int16_t> sourceBodyColors;
    static jvm::JArray<int16_t> sourceSkinColors;
    int npcId{};
    int64_t prevChecksum{};
    jvm::JArray<int> identikit;
    int basId{};
    int64_t checksum{};
    jvm::JArray<int> colors;
    jvm::JArray<jvm::JArray<int> > modelTransformCache;
    bool gender{};

    PlayerAppearance();
    virtual ~PlayerAppearance();

    static void clean();
    static void removeSoft();
    static void clear();
    static int getModelCacheSize();
    jvm::Ref<Model> getPartialHeadModel(int animFrame, int hairId, int jawId, int nextFrame, jvm::Ref<SeqType> seqType, int delayDelta, int beardId);
    void updateChecksum();
    void setGender(bool female);
    void set(jvm::JArray<int> colors, int npcId, bool female, jvm::JArray<int> identikit, int basId);
    void setColor(int i, int color);
    int getAppearanceHash();
    void setIdentikit(int featureIndex, int identikit);
    jvm::Ref<Model> getBodyModel(jvm::JArray<jvm::Ref<SlotAnimation> > slotAnims, int seqNextFrame, jvm::Ref<SeqType> movementSeq, jvm::Ref<SeqType> seq, int movementDelayClock, int seqTweenFrame, int seqDelayClock, int seqFrame, int movementFrame);
    jvm::Ref<Model> getHeadModel(int frame, jvm::Ref<SeqType> seqType, int nextFrame, int delayDelta);

    static void clinit();
};

} // namespace rt4

#endif
