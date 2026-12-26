#ifndef RT4_LOADING_H
#define RT4_LOADING_H

#include "core/Text.h"

namespace rt4 {

// What happens between the start of the program and the title screen.
class Loading {
public:
    static int percentage;
    static Text text;  // about it
    static bool isDone;  // all but the title screen's own map

    static void update();  // once each cycle
};

} // namespace rt4

#endif
