#ifndef RT4_PLAYERSKILLXPTABLE_H
#define RT4_PLAYERSKILLXPTABLE_H

#include "jvm/jvm.h"

namespace rt4 {

class PlayerSkillXpTable {
public:
    static JArray<int> updatedStats;
    static JArray<int> baseLevels;
    static JArray<int> boostedLevels;
    static JArray<int> experience;
    static JArray<int> xpLevelLookup;
    static JArray<bool> ENABLED_SKILLS;
    static int updatedStatsWriterIndex;

    static void clinit();
};

} // namespace rt4

#endif
