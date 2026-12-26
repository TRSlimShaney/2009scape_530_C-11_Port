#ifndef RT4_PLAYERSKILLXPTABLE_H
#define RT4_PLAYERSKILLXPTABLE_H

#include "config/UpdateLog.h"
#include "core/Array.h"

namespace rt4 {

// The player's skills, by number.
class PlayerSkillXpTable {
public:
    enum { SKILLS = 24, MAX_LEVEL = 99 };

    static UpdateLog updates;
    static Array<int> baseLevels;
    static Array<int> boostedLevels;
    static Array<int> experience;

    static int experienceFor(int level);  // from 2 to MAX_LEVEL + 1
    static int levelAt(int experience);   // from 1 to MAX_LEVEL
};

} // namespace rt4

#endif
