#include "config/PlayerSkillXpTable.h"

#include <cmath>

#include "jvm/JavaExternals.h"

namespace rt4 {

JArray<int> PlayerSkillXpTable::updatedStats = JArray<int>(32);
JArray<int> PlayerSkillXpTable::baseLevels = JArray<int>(25);
JArray<int> PlayerSkillXpTable::boostedLevels = JArray<int>(25);
JArray<int> PlayerSkillXpTable::experience = JArray<int>(25);
JArray<int> PlayerSkillXpTable::xpLevelLookup = JArray<int>(99);
JArray<bool> PlayerSkillXpTable::ENABLED_SKILLS = JArray<bool>{true, true, true, true, true, true, true, true, true, true, true, true, true, true, true, true, true,
    true, true, true, true, true, true, true, false};
int PlayerSkillXpTable::updatedStatsWriterIndex = 0;

void PlayerSkillXpTable::clinit() {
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
