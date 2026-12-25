#ifndef RT4_OVERHEADCHAT_H
#define RT4_OVERHEADCHAT_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class OverheadChat {
public:
    static Array<int> COLORS;
    static constexpr int CAPACITY = 50;
    static Array<int> textHalfWidths;
    static Array<int> textHeights;
    static Array<int> effects;
    static Array<int> loops;
    static Array<int> colors;
    static Array<int> screenY;
    static Array<int> screenX;
    static Array<Text> messages;
    static int size;

    static void loop();
};

} // namespace rt4

#endif
