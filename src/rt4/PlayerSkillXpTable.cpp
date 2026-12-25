#include "rt4/PlayerSkillXpTable.h"

#include <cmath>

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

JArray<int> PlayerSkillXpTable::updatedStats;
JArray<int> PlayerSkillXpTable::baseLevels;
JArray<int> PlayerSkillXpTable::boostedLevels;
JArray<int> PlayerSkillXpTable::experience;
JArray<int> PlayerSkillXpTable::xpLevelLookup;
JArray<bool> PlayerSkillXpTable::ENABLED_SKILLS;
int PlayerSkillXpTable::updatedStatsWriterIndex = 0;

PlayerSkillXpTable::PlayerSkillXpTable() {
}

PlayerSkillXpTable::~PlayerSkillXpTable() {
}

// static initializers, in Java's textual order
void PlayerSkillXpTable::clinit() {
    updatedStats = JArray<int>(32);
    baseLevels = JArray<int>(25);
    boostedLevels = JArray<int>(25);
    experience = JArray<int>(25);
    xpLevelLookup = JArray<int>(99);
    ENABLED_SKILLS = JArray<bool>{true, true, true, true, true, true, true, true, true, true, true, true, true, true, true, true, true,
        true, true, true, true, true, true, true, false};
    {
        int totalXp = 0;
        for (int level = 0; level < 99; level++) {
            int nextLevel = level + 1;
            int xpForLevel = jvm::d2i((std::pow(2.0, (double)nextLevel / 7.0) * 300.0 + (double)nextLevel));
            totalXp += xpForLevel;
            PlayerSkillXpTable::xpLevelLookup[level] = totalXp / 4;
        }
    }
}

} // namespace rt4
