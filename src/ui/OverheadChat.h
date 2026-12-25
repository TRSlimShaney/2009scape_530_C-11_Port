#ifndef RT4_OVERHEADCHAT_H
#define RT4_OVERHEADCHAT_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class OverheadChat {
public:
    static JArray<int> COLORS;
    static constexpr int CAPACITY = 50;
    static JArray<int> textHalfWidths;
    static JArray<int> textHeights;
    static JArray<int> effects;
    static JArray<int> loops;
    static JArray<int> colors;
    static JArray<int> screenY;
    static JArray<int> screenX;
    static JArray<Text> messages;
    static int size;

    static void loop();

    static void clinit();
};

} // namespace rt4

#endif
