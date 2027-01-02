#ifndef RT4_GAMESHELL_H
#define RT4_GAMESHELL_H

#include <atomic>
#include <cstdint>
#include <memory>
#include <string>

#include "core/Object.h"
#include "core/Timer.h"
#include "platform/Window.h"

namespace rt4 {

class Client;

// The program around the game: its windows, the canvas in them, and the loop that runs it all on a thread of
// its own.
class GameShell : public platform::WindowListener {
    Client& client_;

public:
    explicit GameShell(Client& client);
    virtual ~GameShell();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only GameShell.cpp knows

    // ---- the windows ----
    std::unique_ptr<platform::Window> mainWindow, fullScreenWindow;
    platform::Window* window();  // the one the game is in now; null before there is one
    int frameWidth = 0, frameHeight = 0;  // its size
    int canvasWidth = 0, canvasHeight = 0;
    int leftMargin = 0, topMargin = 0;  // where the canvas is
    bool focus = false;  // whether it has the keyboard, in this cycle
    std::atomic<bool> fullRedraw{true};     // everything has to be drawn again
    std::atomic<bool> replaceCanvas{false};  // the canvas has to be made anew

    // Lays the canvas out in the window, for one of DisplayMode's modes.
    void placeCanvas(int mode);
    void updateCanvasSize();  // after the window's has changed
    void renewCanvas();  // the keys and buttons that were held on the old one are not on this one
    void paintFrameLetterbox();

    // ---- the HUD's scale. Not in the original ----
    void fitCanvas(int mode);  // placeCanvas's part of it
    // HD's canvas is made smaller than the window by it, and drawn over all of it. The 3D scene still has
    // every pixel of the window.
    double canvasScale = 1.0;
    // How large a scale the window has room for: the game needs 765 x 503.
    static double hudScaleLimit(int width, int height);
    bool hudScaled();
    // After another top interface was opened: a console's login screen has a larger picture than the game, and SD's in a
    // resizable window a smaller one. Whether the picture has another size now.
    bool fitToInterface();
    void fitPicture();  // the software renderer's to the canvas
    void useConsolePicture();  // ConsoleProfile's, in a window of its shape
    // A length on the canvas from a place on it, and that place, in the window's pixels.
    int windowX(int x);
    int windowY(int y);
    int windowWidth(int x, int width);
    int windowHeight(int y, int height);

    // ---- the loop ----
    void startApplication();
    void setFpsTarget(int fps);
    void configureTargetFPS();  // as the settings say
    static int displayFps();  // not in the original: the display's refresh rate
    static const int USED_MEMORY = 128 * 1024 * 1024;  // what the original tells of, where this has no such heap
    double framesPerSecond = 0.0;
    int64_t renderDelta = 0;  // the time since the last frame, in nanoseconds
    double calcRenderDelta(double value);  // what goes on by value * value each second, since the last frame
    Timer timer;
    void resetTimer();  // the game's steps that were missed aren't made up for
    void leave();  // as closing the window does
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
    void turnCamera();
    void setWindowTitle();

    bool hasError_ = false;
};

} // namespace rt4

#endif
