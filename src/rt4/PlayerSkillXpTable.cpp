// rt4/PlayerSkillXpTable.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/PlayerSkillXpTable.h"

#include <cmath>

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- PlayerSkillXpTable ----------------------------------------------------

jvm::JArray<jint> PlayerSkillXpTable::updatedStats;
jvm::JArray<jint> PlayerSkillXpTable::baseLevels;
jvm::JArray<jint> PlayerSkillXpTable::boostedLevels;
jvm::JArray<jint> PlayerSkillXpTable::experience;
jvm::JArray<jint> PlayerSkillXpTable::xpLevelLookup;
jvm::JArray<jboolean> PlayerSkillXpTable::ENABLED_SKILLS;
jint PlayerSkillXpTable::updatedStatsWriterIndex = 0;

PlayerSkillXpTable::PlayerSkillXpTable() {
}

PlayerSkillXpTable::~PlayerSkillXpTable() {
}

// static initializers, in Java's textual order
void PlayerSkillXpTable::clinit() {
    updatedStats = jvm::JArray<jint>(32);
    baseLevels = jvm::JArray<jint>(25);
    boostedLevels = jvm::JArray<jint>(25);
    experience = jvm::JArray<jint>(25);
    xpLevelLookup = jvm::JArray<jint>(99);
    ENABLED_SKILLS = jvm::JArray<jboolean>{true, true, true, true, true, true, true, true, true, true, true, true, true, true, true, true, true,
        true, true, true, true, true, true, true, false};
    {
        jint totalXp = 0;
        for (jint level = 0; level < 99; level++) {
            jint nextLevel = level + 1;
            jint xpForLevel = jvm::d2i((std::pow(2.0, (jdouble)nextLevel / 7.0) * 300.0 + (jdouble)nextLevel));
            totalXp += xpForLevel;
            PlayerSkillXpTable::xpLevelLookup[level] = totalXp / 4;
        }
    }
}


} // namespace rt4
