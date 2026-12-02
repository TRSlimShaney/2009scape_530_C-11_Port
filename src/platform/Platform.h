// The platform layer (PORTING_PLAN.md section 3): owns SDL, runs the event loop on the main
// thread and turns SDL events into AWT events for the listeners in platform/jext.h.
#ifndef RT4_PLATFORM_PLATFORM_H
#define RT4_PLATFORM_PLATFORM_H

#include <functional>
#include <string>
#include "jvm/jtypes.h"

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

// Display information for DisplayMode/FullScreenManager and the FPS target.
jint displayRefreshRate();

// System.getProperty for the keys the client reads (java.vendor, os.name, user.home, ...).
// Returns false where Java would return null. Overrides come from -D<key>=<value> arguments.
bool getProperty(const std::string& key, std::string& out);
void setProperty(const std::string& key, const std::string& value);

// System.getenv
bool getEnv(const std::string& key, std::string& out);

} // namespace platform

#endif
