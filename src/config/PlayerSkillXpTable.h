#ifndef RT4_PLAYERSKILLXPTABLE_H
#define RT4_PLAYERSKILLXPTABLE_H

#include "config/UpdateLog.h"
#include "core/UniqueArray.h"

namespace rt4 {

// The player's skills, by number.
class PlayerSkillXpTable {
public:
    enum { SKILLS = 24, MAX_LEVEL = 99 };

    UpdateLog updates;
    UniqueArray<int> baseLevels = UniqueArray<int>(25);
    UniqueArray<int> boostedLevels = UniqueArray<int>(25);
    UniqueArray<int> experience = UniqueArray<int>(25);

    static int experienceFor(int level);  // from 2 to MAX_LEVEL + 1
    static int levelAt(int experience);   // from 1 to MAX_LEVEL
};

} // namespace rt4

#endif
