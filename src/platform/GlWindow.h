#ifndef RT4_PLATFORM_GLWINDOW_H
#define RT4_PLATFORM_GLWINDOW_H

namespace platform {

class Window;
struct WindowState;

// A window that is drawn in with OpenGL while this exists; before and after, it shows its own pixels.
class GlWindow {
public:
    // samples: for multisampling, 0 for none. The window is made anew if it has another count; -1 for
    // the one it has. Throws if it can't have OpenGL. The window has to last longer than this.
    GlWindow(Window& window, int samples);
    ~GlWindow();  // on the thread it was made current on, if it was
    GlWindow(const GlWindow&) = delete;
    GlWindow& operator=(const GlWindow&) = delete;

    // Gives this thread its context, made the first time, and loads platform/OpenGL.h's functions.
    bool makeCurrent();
    void swapBuffers();
    // Draws the last picture again, for a window whose picture has a size of its own (Window::setPicture). False for others.
    bool restorePicture();
    // Where the canvas's lower left corner is in the window, counted from the window's.
    void getCanvasOrigin(int& x, int& y) const;

private:
    WindowState& state_;
    void* context_ = nullptr;
    bool isCurrent_ = false;
    unsigned pictureBuffer_ = 0;  // a framebuffer with the last picture

    void stretchPicture(int width, int height);
};

} // namespace platform

#endif
