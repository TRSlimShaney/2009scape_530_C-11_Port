// The system the game runs on: SDL's events, the display, the program's options. The thread that calls init
// is the platform's from then on; the game runs on one of its own.
#ifndef RT4_PLATFORM_PLATFORM_H
#define RT4_PLATFORM_PLATFORM_H

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "core/Options.h"

namespace platform {

bool init();  // once, before any window is made
[[noreturn]] void runEventLoop();  // on the platform's thread, until exit is called
void catchUp();  // instead, now and then: handles what has happened and shows what was drawn, without waiting (OneThread)

// Runs fn on the platform's thread some time later, or now if this is it.
void post(const std::function<void()>& fn);

[[noreturn]] void exit(int code);
// From now on exit() starts the program again, as it was started.
void restartOnExit();
void keepArguments(char** argv);  // main's, for that
void startAgainIfAsked();         // exit()'s

void noteFrame();  // that it is done, for -Drt4.frameTimes (TestControl.cpp)
// Whether -Drt4.control and -Drt4.click may play input: not on a public server, where that would be a bot.
void allowPlayedInput(bool isAllowed);
void sleep(int64_t milliseconds);  // not at all for 0 or less

// ---- the first display ----
int displayRefreshRate();  // 0 if unknown
void displayArea(int& width, int& height);  // without its taskbar; 0 x 0 if unknown
struct DisplayModeInfo { int width, height, bitDepth, refreshRate; };
std::vector<DisplayModeInfo> displayModes();
bool currentDisplayMode(DisplayModeInfo& mode);  // false if there is no display

// The program's options, -D<key>=<value>. False if it isn't there.

} // namespace platform

#endif
