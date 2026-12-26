#ifndef RT4_GAMESHELL_H
#define RT4_GAMESHELL_H

#include <atomic>
#include <cstdint>
#include <memory>
#include <string>

#include "core/Object.h"
#include "platform/Window.h"

namespace rt4 {

class Timer;

// The program around the game: its windows, the canvas in them, and the loop that runs it all on a thread of
// its own.
class GameShell : public platform::WindowListener {
public:
    virtual ~GameShell() {}
    static Borrowed<GameShell> instance;

    // ---- the windows ----
    static std::unique_ptr<platform::Window> mainWindow, fullScreenWindow;
    static platform::Window* window();  // the one the game is in now; null before there is one
    static int frameWidth, frameHeight;  // its size
    static int canvasWidth, canvasHeight;
    static int leftMargin, topMargin;  // where the canvas is
    static bool focus;  // whether it has the keyboard, in this cycle
    static std::atomic<bool> fullRedraw;     // everything has to be drawn again
    static std::atomic<bool> replaceCanvas;  // the canvas has to be made anew

    // Lays the canvas out in the window, for one of DisplayMode's modes.
    static void placeCanvas(int mode);
    static void updateCanvasSize();  // after the window's has changed
    void renewCanvas();  // the keys and buttons that were held on the old one are not on this one
    static void paintFrameLetterbox();

    // ---- the HUD's scale. Not in the original ----
    static void fitCanvas(int mode);  // placeCanvas's part of it
    // HD's canvas is made smaller than the window by it, and drawn over all of it. The 3D scene still has
    // every pixel of the window.
    static double canvasScale;
    // How large a scale the window has room for: the game needs 765 x 503.
    static double hudScaleLimit(int width, int height);
    static bool hudScaled();
    // A length on the canvas from a place on it, and that place, in the window's pixels.
    static int windowX(int x);
    static int windowY(int y);
    static int windowWidth(int x, int width);
    static int windowHeight(int y, int height);

    // ---- the loop ----
    void startApplication();
    static void setFpsTarget(int fps);
    static void configureTargetFPS();  // as the settings say
    static int displayFps();  // not in the original: the display's refresh rate
    static const int USED_MEMORY = 128 * 1024 * 1024;  // what the original tells of, where this has no such heap
    static double framesPerSecond;
    static int64_t renderDelta;  // the time since the last frame, in nanoseconds
    static double calcRenderDelta(double value);  // what goes on by value * value each second, since the last frame
    static Timer timer;
    static void resetTimer();  // the game's steps that were missed aren't made up for
    static void leave();  // as closing the window does
    void error(const std::string& name);  // tells of the first

    // The game's own part
    virtual void mainInit() = 0;
    virtual void mainLoop() = 0;  // 50 times a second
    virtual void mainRedraw() = 0;
    virtual void mainQuit() = 0;

    // ---- what the window tells ----
    void closing() override;
    void focusChanged(bool hasFocus) override;
    void uncovered() override;
    void keyPressed(int key) override;
    void keyReleased(int key) override;
    void typed(int c) override;
    void mouseMoved(int x, int y) override;
    void mouseLeft() override;
    void mousePressed(int x, int y, bool isRight) override;
    void mouseReleased() override;
    void wheelTurned(int by) override;

private:
    void run();
    void loop();
    void shutdown();
    void updateGame();
    void redraw();
    static void turnCamera();
    static void setWindowTitle();

    bool hasError_ = false;
};

} // namespace rt4

#endif
