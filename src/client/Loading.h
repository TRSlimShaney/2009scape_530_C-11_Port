#ifndef RT4_LOADING_H
#define RT4_LOADING_H

#include <memory>

#include "core/Text.h"

namespace rt4 {

// What happens between the start of the program and the title screen.
class Loading {
public:
    Loading();
    ~Loading();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only Loading.cpp knows

    int percentage = 10;
    Text text = "";  // about it
    bool isDone = false;  // all but the title screen's own map

    void update();  // once each cycle
};

} // namespace rt4

#endif
