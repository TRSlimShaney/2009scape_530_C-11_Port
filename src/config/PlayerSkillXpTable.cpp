#include "config/PlayerSkillXpTable.h"

#include <array>
#include <cmath>

#include "core/UniqueArray.h"

namespace rt4 {

namespace {

// What level 2, 3 and so on take.
std::array<int, PlayerSkillXpTable::MAX_LEVEL> levelTable() {
    std::array<int, PlayerSkillXpTable::MAX_LEVEL> table;
    int points = 0;
    for (int i = 0; i < (int)table.size(); i++) {
        const int level = i + 1;
        points += (int)(std::pow(2.0, level / 7.0) * 300.0 + level);
        table[i] = points / 4;
    }
    return table;
}

} // namespace

UpdateLog PlayerSkillXpTable::updates;
UniqueArray<int> PlayerSkillXpTable::baseLevels = UniqueArray<int>(25);
UniqueArray<int> PlayerSkillXpTable::boostedLevels = UniqueArray<int>(25);
UniqueArray<int> PlayerSkillXpTable::experience = UniqueArray<int>(25);

int PlayerSkillXpTable::experienceFor(int level) {
    static const std::array<int, MAX_LEVEL> table = levelTable();
    return table.at(level - 2);
}

int PlayerSkillXpTable::levelAt(int experience) {
    int level = 1;
    while (level < MAX_LEVEL && experienceFor(level + 1) <= experience) level++;
    return level;
}

} // namespace rt4
