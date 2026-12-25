#ifndef RT4_PLAYERSKILLXPTABLE_H
#define RT4_PLAYERSKILLXPTABLE_H

#include "jvm/jvm.h"

namespace rt4 {

class PlayerSkillXpTable : public jvm::JObject {
public:
    static jvm::JArray<int> updatedStats;
    static jvm::JArray<int> baseLevels;
    static jvm::JArray<int> boostedLevels;
    static jvm::JArray<int> experience;
    static jvm::JArray<int> xpLevelLookup;
    static jvm::JArray<bool> ENABLED_SKILLS;
    static int updatedStatsWriterIndex;

    PlayerSkillXpTable();
    virtual ~PlayerSkillXpTable();

    static void clinit();
};

} // namespace rt4

#endif
