#include "rt4/PlayerSkillXpTable.h"

#include <cmath>

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<int> PlayerSkillXpTable::updatedStats;
jvm::JArray<int> PlayerSkillXpTable::baseLevels;
jvm::JArray<int> PlayerSkillXpTable::boostedLevels;
jvm::JArray<int> PlayerSkillXpTable::experience;
jvm::JArray<int> PlayerSkillXpTable::xpLevelLookup;
jvm::JArray<bool> PlayerSkillXpTable::ENABLED_SKILLS;
int PlayerSkillXpTable::updatedStatsWriterIndex = 0;

PlayerSkillXpTable::PlayerSkillXpTable() {
}

PlayerSkillXpTable::~PlayerSkillXpTable() {
}

// static initializers, in Java's textual order
void PlayerSkillXpTable::clinit() {
    updatedStats = jvm::JArray<int>(32);
    baseLevels = jvm::JArray<int>(25);
    boostedLevels = jvm::JArray<int>(25);
    experience = jvm::JArray<int>(25);
    xpLevelLookup = jvm::JArray<int>(99);
    ENABLED_SKILLS = jvm::JArray<bool>{true, true, true, true, true, true, true, true, true, true, true, true, true, true, true, true, true,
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
