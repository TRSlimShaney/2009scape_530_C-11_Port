// The platform layer (PORTING_PLAN.md section 3): owns SDL, runs the event loop on the main
// thread and turns SDL events into AWT events for the listeners in platform/jext.h.
#ifndef RT4_PLATFORM_PLATFORM_H
#define RT4_PLATFORM_PLATFORM_H

#include <cstdint>
#include <functional>
#include <string>
#include <vector>
#include "jvm/jtypes.h"

namespace jext { class java_awt_Window; }

namespace platform {

// Initialises SDL video and events. Call once from main() before any window is created.
bool init();

// Runs the event loop on the calling (main) thread until exit() is called or the last window
// closes and the client asks to quit. Returns the exit code.
int runEventLoop();

// Runs fn on the platform thread (asynchronously; from the platform thread itself, immediately).
void post(const std::function<void()>& fn);
bool onPlatformThread();

// System.exit(code): flushes stdio and terminates the process.
[[noreturn]] void exit(int code);
// From now on exit() starts the program again, as it was started. Not in Java.
void restartOnExit();
void keepArguments(char** argv);  // main's, for that
void startAgainIfAsked();         // exit()'s

// java.awt.Robot.mouseMove: moves the pointer to (x, y) on the screen.
void mouseMoveGlobal(int x, int y);

// Display information for DisplayMode/FullScreenManager and the FPS target.
jint displayRefreshRate();
// The size of the first display without its taskbar (0 x 0 if unknown). Not in Java.
void displayArea(int& width, int& height);

// java.awt.GraphicsDevice for the first display (FullScreenManager). A display mode is width,
// height, bit depth and refresh rate; the bit depth is AWT's (32 for 4-byte pixels).
struct DisplayModeInfo { int width, height, bitDepth, refreshRate; };
bool hasDisplay();
std::vector<DisplayModeInfo> displayModes();
// The mode the display is in now (with a full-screen window, the window's mode).
bool currentDisplayMode(DisplayModeInfo& out);
// GraphicsDevice.setFullScreenWindow: window takes the whole display (null: none does).
void setFullScreenWindow(jext::java_awt_Window* window);
// GraphicsDevice.setDisplayMode, for the full-screen window: the closest mode SDL has.
void setDisplayMode(const DisplayModeInfo& mode);

// An audio output line (javax.sound.sampled.SourceDataLine): signed 16-bit little-endian PCM.
// open returns 0 when no device can be opened. write blocks while the line holds bufferFrames.
intptr_t audioOpen(int sampleRate, int channels, int bufferFrames);
void audioWrite(intptr_t line, const void* pcm, int bytes);
int audioQueuedBytes(intptr_t line);
void audioFlush(intptr_t line);
void audioClose(intptr_t line);

// System.getProperty for the keys the client reads (java.vendor, os.name, user.home, ...).
// Returns false where Java would return null. Overrides come from -D<key>=<value> arguments.
bool getProperty(const std::string& key, std::string& out);
void setProperty(const std::string& key, const std::string& value);

// System.getenv
bool getEnv(const std::string& key, std::string& out);

} // namespace platform

#endif
