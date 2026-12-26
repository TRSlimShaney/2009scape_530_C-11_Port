#ifndef RT4_FULLSCREEN_H
#define RT4_FULLSCREEN_H

#include <vector>

#include "platform/Platform.h"
#include "platform/jext.h"

namespace rt4 {

// The whole display for a window of its own.
class FullScreen {
public:
    static std::vector<platform::DisplayModeInfo> modes();  // the display's
    static Ref<jext::java_awt_Frame> enter(int width, int height);  // null if that can't be done
    static void leave(const Ref<jext::java_awt_Frame>& frame);
    static bool isOn();
};

} // namespace rt4

#endif
