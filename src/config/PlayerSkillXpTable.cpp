#include "config/PlayerSkillXpTable.h"

#include <cmath>

#include "jvm/JavaExternals.h"

namespace rt4 {

UpdateLog PlayerSkillXpTable::updates;
Array<int> PlayerSkillXpTable::baseLevels = Array<int>(25);
Array<int> PlayerSkillXpTable::boostedLevels = Array<int>(25);
Array<int> PlayerSkillXpTable::experience = Array<int>(25);
Array<int> PlayerSkillXpTable::xpLevelLookup = Array<int>(99);
Array<bool> PlayerSkillXpTable::ENABLED_SKILLS = Array<bool>{true, true, true, true, true, true, true, true, true, true, true, true, true, true, true, true, true,
    true, true, true, true, true, true, true, false};

void PlayerSkillXpTable::clinit() {
    {
        int totalXp = 0;
        for (int level = 0; level < 99; level++) {
            int nextLevel = level + 1;
            int xpForLevel = truncToInt(std::pow(2.0, (double)nextLevel / 7.0) * 300.0 + (double)nextLevel);
            totalXp += xpForLevel;
            PlayerSkillXpTable::xpLevelLookup[level] = totalXp / 4;
        }
    }
}

} // namespace rt4
