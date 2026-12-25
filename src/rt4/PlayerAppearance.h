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
    static JArray<JArray<int16_t>> GAME0_DESTINATION_BODY_COLORS;
    static JArray<JArray<int16_t>> GAME0_DESTINATION_SKIN_COLORS;
    static JArray<int16_t> GAME0_SOURCE_SKIN_COLORS;
    static JArray<int16_t> GAME0_SOURCE_BODY_COLORS;
    static JArray<int16_t> GAME1_SOURCE_SKIN_COLORS;
    static JArray<int16_t> GAME1_SOURCE_BODY_COLORS;
    static JArray<JArray<int16_t>> GAME1_DESTINATION_SKIN_COLORS;
    static JArray<JArray<int16_t>> GAME1_DESTINATION_BODY_COLORS;
    static JArray<int> BASE_PART_MAP;
    static JArray<Ref<SeqType>> slotSeqTypes;
    static JArray<int> slotTweenFrames;
    static Ref<SoftLruHashTable> bodyModels;
    static Ref<SoftLruHashTable> headModels;
    static JArray<int> MALE_FEATURES;
    static Ref<PlayerAppearance> DEFAULT;
    static JArray<int> FEMALE_FEATURES;
    static JArray<Ref<AnimFrameset>> slotCurrentFramesets;
    static JArray<int> slotFrameDelays;
    static JArray<Ref<AnimFrameset>> slotTweenFramesets;
    static JArray<int> slotDelayClocks;
    static JArray<int> slotCurrentFrames;
    static JArray<JArray<int16_t>> destinationBodyColors;
    static JArray<JArray<int16_t>> destinationSkinColors;
    static JArray<int16_t> sourceBodyColors;
    static JArray<int16_t> sourceSkinColors;
    int npcId{};
    int64_t prevChecksum{};
    JArray<int> identikit;
    int basId{};
    int64_t checksum{};
    JArray<int> colors;
    JArray<JArray<int>> modelTransformCache;
    bool gender{};

    PlayerAppearance();
    virtual ~PlayerAppearance();

    static void clean();
    static void removeSoft();
    static void clear();
    static int getModelCacheSize();
    Ref<Model> getPartialHeadModel(int animFrame, int hairId, int jawId, int nextFrame, Ref<SeqType> seqType, int delayDelta, int beardId);
    void updateChecksum();
    void setGender(bool female);
    void set(JArray<int> colors, int npcId, bool female, JArray<int> identikit, int basId);
    void setColor(int i, int color);
    int getAppearanceHash();
    void setIdentikit(int featureIndex, int identikit);
    Ref<Model> getBodyModel(JArray<Ref<SlotAnimation>> slotAnims, int seqNextFrame, Ref<SeqType> movementSeq, Ref<SeqType> seq, int movementDelayClock, int seqTweenFrame, int seqDelayClock, int seqFrame, int movementFrame);
    Ref<Model> getHeadModel(int frame, Ref<SeqType> seqType, int nextFrame, int delayDelta);

    static void clinit();
};

} // namespace rt4

#endif
