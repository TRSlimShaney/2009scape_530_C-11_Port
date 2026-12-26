#ifndef RT4_PLATFORM_GLWINDOW_H
#define RT4_PLATFORM_GLWINDOW_H

#include "core/Object.h"

namespace jext { class java_awt_Canvas; }

namespace platform {

struct WindowState;

// The window that a canvas is in, drawn in with OpenGL while this exists; until then, and after, it
// shows the canvas's own pixels.
class GlWindow {
public:
    // samples: for multisampling, 0 for none. The window is made anew if it has another count; -1 for
    // the one it has. Throws if the canvas isn't in a window, or that can't have OpenGL.
    GlWindow(const rt4::Ref<jext::java_awt_Canvas>& canvas, int samples);
    ~GlWindow();  // on the thread it was made current on, if it was
    GlWindow(const GlWindow&) = delete;
    GlWindow& operator=(const GlWindow&) = delete;

    // Gives this thread its context, made the first time, and loads platform/OpenGL.h's functions.
    bool makeCurrent();
    void swapBuffers();
    // Where the canvas's lower left corner is in the window, counted from the window's.
    void getCanvasOrigin(int& x, int& y) const;

private:
    rt4::Ref<jext::java_awt_Canvas> canvas_;
    WindowState* window_;
    void* context_ = nullptr;
    bool current_ = false;
};

} // namespace platform

#endif
