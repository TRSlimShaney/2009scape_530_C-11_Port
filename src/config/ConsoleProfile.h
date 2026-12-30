// Not in the original: the client as it could run on a console, tried out on a computer. -Drt4.console turns it on:
// HD cut down to what an original Xbox or a Wii has room for, or with -Drt4.console=sd SD for a PlayStation 2, in a window of a console's size, with the memory counted
// (client/MemoryMeter.h). The player's settings are neither used for the picture nor written over.
#ifndef RT4_CONSOLEPROFILE_H
#define RT4_CONSOLEPROFILE_H

namespace rt4 {

class Preferences;

class ConsoleProfile {
public:
    static const int WIDTH = 640, HEIGHT = 480;        // of the picture
    static const int SD_WIDTH = 765, SD_HEIGHT = 503;  // SD's, the only size it has
    static const int SD_OUTPUT_WIDTH = 512, SD_OUTPUT_HEIGHT = 448;  // the PlayStation 2's: its graphics chip makes SD's picture smaller
    // MB. The Xbox's, which its graphics share, or the PlayStation 2's, which has 4 more for the screen; and how many of
    // them are for the system, the program and its stacks: a guess
    static int memory() { return isSd_ ? 32 : 64; }
    static int system() { return isSd_ ? 7 : 10; }

    static bool isOn() { return isOn_; }
    static bool isSd() { return isOn_ && isSd_; }
    static int width() { return isSd_ ? SD_WIDTH : WIDTH; }
    static int height() { return isSd_ ? SD_HEIGHT : HEIGHT; }
    static void turn(bool on, bool sd = false) { isOn_ = on; isSd_ = on && sd; }  // before the client starts
    static void apply(Preferences& preferences);  // after they are read

    // Anamorphic: the picture has as many pixels, but is laid out for a television that shows it at 16:9. Kept in a file
    // of its own. Not for SD, whose layout has one size.
    static bool isWide() { return isOn_ && !isSd_ && isWide_; }
    static void setWide(bool wide) { isWide_ = wide; }
    static void load();
    static void save();

private:
    static bool isOn_, isSd_, isWide_;
};

} // namespace rt4

#endif
