#ifndef RT4_PLAYERSKILLXPTABLE_H
#define RT4_PLAYERSKILLXPTABLE_H

#include "config/UpdateLog.h"
#include "jvm/jvm.h"

namespace rt4 {

class PlayerSkillXpTable {
public:
    static UpdateLog updates;
    static Array<int> baseLevels;
    static Array<int> boostedLevels;
    static Array<int> experience;
    static Array<int> xpLevelLookup;
    static Array<bool> ENABLED_SKILLS;

    static void clinit();
};

} // namespace rt4

#endif
