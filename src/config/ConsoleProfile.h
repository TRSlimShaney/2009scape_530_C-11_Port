// Not in the original: the client as it could run on a console, tried out on a computer. -Drt4.console turns it on:
// HD cut down to what an original Xbox or a Wii has room for, in a window of a console's size, with the memory counted
// (client/MemoryMeter.h). The player's settings are neither used for the picture nor written over.
#ifndef RT4_CONSOLEPROFILE_H
#define RT4_CONSOLEPROFILE_H

namespace rt4 {

class Preferences;

class ConsoleProfile {
public:
    static const int WIDTH = 640, HEIGHT = 480;  // of the picture
    static const int MEMORY = 64;                // MB, the Xbox's, which its graphics share
    static const int SYSTEM = 10;                // of those for the system, the program and its stacks: a guess

    static bool isOn() { return isOn_; }
    static void turn(bool on) { isOn_ = on; }  // before the client starts
    static void apply(Preferences& preferences);  // after they are read

    // Anamorphic: the picture has as many pixels, but is laid out for a television that shows it at 16:9. Kept in a file
    // of its own.
    static bool isWide() { return isOn_ && isWide_; }
    static void setWide(bool wide) { isWide_ = wide; }
    static void load();
    static void save();

private:
    static bool isOn_, isWide_;
};

} // namespace rt4

#endif
