#ifndef RT4_PLATFORM_WINDOW_H
#define RT4_PLATFORM_WINDOW_H

#include <cstdint>
#include <string>

#include "platform/Scaling.h"

namespace platform {

struct WindowState;
struct DisplayModeInfo;

// A window on the screen. The game's picture, the canvas, has a place in it. All of this can be called from
// any thread; the window itself belongs to the platform's.
class Window {
public:
    typedef Scaling::Box Box;
    struct Size { int width, height; };

    Window();
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    void show();
    void toFront();
    void center();
    Size size() const;
    void setSize(int width, int height);
    // Has the game draw a picture of this size, whatever the window's: size() is then the picture's. It is shown as large
    // as fits in this shape, as a television does with a console's. Unless it is kept, the window has no pixels of its own:
    // drawing waits until they are the graphics card's. output: the pixels that the console sends to the television, if they
    // are fewer than the picture's (not for OpenGL); else 0, 0.
    void setPicture(const Size& picture, const Size& shape, bool isKept, const Size& output);
    Size shownSize() const;  // the window's own
    void setTitle(const std::string& title);
    void setIcon(const int* rgb, int width, int height);

    // Has it take the whole display, in the mode that is closest to this one. False if it can't.
    bool fillDisplay(const DisplayModeInfo& mode);

    // Where the canvas is now. A window gets no input while it has none.
    void setCanvas(const Box& place);
    void removeCanvas();
    // Pixels are 0x00RRGGBB. What is outside the canvas, or the window, isn't drawn.
    void drawOnCanvas(const int* pixels, int width, int height, const Box& part);
    void fillOnCanvas(const Box& area, int rgb);
    void fill(const Box& area, int rgb);  // anywhere in the window

    WindowState* state() const { return state_; }

private:
    WindowState* const state_;
};

// The display is given back, and has its own mode again.
void endFullScreen();

// What the windows with a canvas tell, on the platform's thread. Places are on the canvas.
class WindowListener {
public:
    virtual ~WindowListener() {}
    virtual void closing() = 0;
    virtual void focusChanged(bool hasFocus) = 0;
    virtual void uncovered() = 0;  // it has to be drawn again
    virtual void keyPressed(int key) = 0;  // the game's number of it (platform/Keys.h), -1 for others
    virtual void keyReleased(int key) = 0;
    virtual void typed(int c) = 0;  // in UTF-16
    virtual void mouseMoved(int x, int y) = 0;
    virtual void mouseLeft() = 0;
    virtual void mousePressed(int x, int y, bool isRight) = 0;
    virtual void mouseReleased() = 0;
    virtual void wheelTurned(int by) = 0;  // down positive
};
void setWindowListener(WindowListener* listener);

// The pointer's look, in all windows. argb: width x height pixels.
void setCursor(const int* argb, int width, int height, int hotX, int hotY);
void setUsualCursor();

} // namespace platform

#endif
