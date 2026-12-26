#ifndef RT4_PLAYERCOLORS_H
#define RT4_PLAYERCOLORS_H

#include <cstdint>
#include <vector>

namespace rt4 {

// The colors to choose from for each of the five parts of a player that can be colored
struct PlayerColors {
    // Those in the models, which are changed to the chosen one of these. Some parts have a second color.
    std::vector<int16_t> from, from2;
    std::vector<std::vector<int16_t>> to, to2;

    static const PlayerColors& of(int game);
};

} // namespace rt4

#endif
