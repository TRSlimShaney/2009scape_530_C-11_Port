// Not in the original: the client as it could run on a console, tried out on a computer. -Drt4.console turns it on:
// HD cut down to what an original Xbox or a Wii has room for, or with -Drt4.console=sd SD for a PlayStation 2, in a window of a console's size, with the memory counted
// (client/MemoryMeter.h). The player's settings for a computer aren't written over.
#ifndef RT4_CONSOLEPROFILE_H
#define RT4_CONSOLEPROFILE_H


namespace rt4 {

class Preferences;

class ConsoleProfile {
public:
    static const int WIDTH = 640, HEIGHT = 480;        // of the picture
    static const int SD_WIDTH = 765, SD_HEIGHT = 503;  // SD's: the original has no layout for less
    static const int SD_WIDE_WIDTH = 894;              // as high, at 16:9
    static const int SD_OUTPUT_WIDTH = 512, SD_OUTPUT_HEIGHT = 448;  // the PlayStation 2's: its graphics chip makes SD's picture smaller
    // MB. The Xbox's, which its graphics share, or the PlayStation 2's, which has 4 more for the screen; and how many of
    // them are for the system, the program and its stacks: a guess
    static int memory() { return isSd_ ? 32 : 64; }
    static int system() { return isSd_ ? 7 : 10; }

    static bool isOn() { return isOn_; }
    static bool isSd() { return isOn_ && isSd_; }
    static int width() { return !isSd_ ? WIDTH : isNative() ? SD_OUTPUT_WIDTH : isWide() ? SD_WIDE_WIDTH : SD_WIDTH; }
    static int height() { return !isSd_ ? HEIGHT : isNative() ? SD_OUTPUT_HEIGHT : SD_HEIGHT; }
    static void turn(bool on, bool sd = false) { isOn_ = on; isSd_ = on && sd; }  // before the client starts
    // SD with the interfaces of a resizable window, which lie over a scene as large as the picture
    static bool hasLargeView() { return isSd() && hasLargeView_; }
    static void setLargeView(bool large) { hasLargeView_ = large; }  // before the client starts
    // The large view's interfaces are laid out for the television's own pixels (ui/NativeLayout.h), so that text stays sharp. The
    // login screen isn't.
    static bool isNative() { return hasLargeView() && isInGame_; }
    static bool setInGame(bool inGame);  // whether the picture has another size now
    // The player's settings on a console are kept in a file of its own, one for each kind.
    static const char* preferencesFile() { return isSd_ ? "console_sd_preferences.dat" : "console_hd_preferences.dat"; }
    enum FrameTarget { SLOW = 20, FAST = 30 };  // frames a second
    static void setFrameTarget(Preferences& preferences, int fps);  // SLOW has a farther view
    static void begin(Preferences& preferences);  // as they are at the first start
    static void fix(Preferences& preferences);    // those that a console has no choice of, whenever they are read

    // Anamorphic: the picture has as many pixels, but is laid out for a television that shows it at 16:9. Kept in a file
    // of its own. SD draws a wider scene, and the PlayStation 2's chip makes it as narrow as the other. Not for SD's own
    // interfaces, whose layout has one size.
    static bool canBeWide() { return isOn_ && (!isSd_ || hasLargeView_); }
    static bool isWide() { return canBeWide() && isWide_; }
    static void setWide(bool wide) { isWide_ = wide; }
    // The native layout's minimap: always there, or only while a button of the controller is held
    static bool hasMapAlways() { return hasMapAlways_; }
    static void setMapAlways(bool always) { hasMapAlways_ = always; }
    // The large view's login screen lies over a part of the world, as HD's, instead of over SD's picture with flames
    static bool hasLoginScene() { return hasLargeView() && hasLoginScene_; }
    static bool wantsLoginScene() { return wantsLoginScene_; }
    static void setLoginScene(bool scene) { wantsLoginScene_ = scene; }  // from the next openLogin() on
    static void openLogin() { hasLoginScene_ = wantsLoginScene_; }
    // The PlayStation 2's chip smooths the edges in the scene (ps2/client/Smooth.cpp)
    static bool hasSmoothEdges() { return hasSmoothEdges_; }
    static void setSmoothEdges(bool smooth) { hasSmoothEdges_ = smooth; }
    static void load();
    static void save();

private:
    static bool isOn_, isSd_, isWide_, hasLargeView_, isInGame_, hasMapAlways_, hasLoginScene_, wantsLoginScene_, hasSmoothEdges_;
};

} // namespace rt4

#endif
