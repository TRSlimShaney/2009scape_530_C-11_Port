// The platform side of SignLink's full screen and cursor requests (FullScreenManager,
// CursorManager) on SDL's dummy video driver: a display that exists only in memory, so going full
// screen changes no real monitor. There is no Java golden: the AWT calls these stand for have no
// output to compare, so this checks what the client relies on.
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#define SDL_MAIN_HANDLED
#include <SDL.h>

#include "jvm/QuickExit.h"
#include "platform/Platform.h"
#include "platform/jext.h"
#include "rt4/CursorManager.h"
#include "rt4/FullScreenManager.h"

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

namespace {

int failures = 0;

void expect(bool ok, const std::string& what) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str());
    if (!ok) failures++;
}

int run() {
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    if (!platform::init()) {
        std::printf("FAIL platform::init: %s\n", SDL_GetError());
        return 1;
    }

    // FullScreenManager: the display's modes, as AWT gives them (width, height, bits, refresh)
    Ref<rt4::FullScreenManager> fullScreen = jnew<rt4::FullScreenManager>();
    JArray<jint> modes = fullScreen->getDisplayModes();
    expect(modes.length() >= 4 && modes.length() % 4 == 0, "getDisplayModes: " + std::to_string(modes.length() / 4) + " modes");
    for (jint i = 0; i + 3 < modes.length(); i += 4)
        std::printf("     mode %dx%d %d bits %d Hz\n", modes[i], modes[i + 1], modes[i + 2], modes[i + 3]);
    platform::DisplayModeInfo before;
    expect(platform::currentDisplayMode(before), "current mode " + std::to_string(before.width) + "x" + std::to_string(before.height));

    // SignLink's request 6: a frame, made full screen in the first mode (refresh rate 0: the
    // manager picks the one closest to the current mode's)
    if (modes.length() >= 4) {
        Ref<jext::java_awt_Frame> frame = jnew<jext::java_awt_Frame>();
        frame->setResizable(false);
        fullScreen->enter(0, modes[2], modes[1], frame, modes[0]);
        expect(fullScreen->previousDisplayMode != nullptr, "enter keeps the previous mode");
        // DisplayMode.setWindowMode lays the canvas out by the frame's size right after
        expect(frame->getWidth() == modes[0] && frame->getHeight() == modes[1],
               "the frame takes the mode's size: " + std::to_string(frame->getWidth()) + "x" + std::to_string(frame->getHeight()));
        bool threw = false;
        try {
            fullScreen->exit();  // throws if the display did not return to the previous mode
        } catch (const jvm::Throwable& t) {
            threw = true;
            std::printf("     %s\n", t.what());
        }
        expect(!threw && fullScreen->previousDisplayMode == nullptr, "exit returns to the previous mode");
        platform::DisplayModeInfo after;
        expect(platform::currentDisplayMode(after) && after.width == before.width && after.height == before.height, "the display is back in its mode");
        frame->setVisible(false);
    }

    // Leaving full screen: the client drops its full-screen frame, then GameShell.addCanvas removes
    // the canvas from the canvas's parent, which must still be that frame (Java's reference keeps
    // it alive)
    {
        Ref<jext::java_awt_Canvas> child = jnew<jext::java_awt_Canvas>();
        {
            Ref<jext::java_awt_Frame> dropped = jnew<jext::java_awt_Frame>();
            dropped->add(child);
        }
        Ref<jext::java_awt_Container> parent = child->getParent();
        expect(parent != nullptr, "a component keeps its parent alive");
        if (parent != nullptr) parent->remove(child);
        expect(child->getParent() == nullptr, "removing it lets the parent go");
    }

    // CursorManager: request 17 (a sprite cursor, then the default), and 15 (hide the pointer
    // over a component, then let it go)
    Ref<rt4::CursorManager> cursors = jnew<rt4::CursorManager>();
    Ref<jext::java_awt_Canvas> canvas = jnew<jext::java_awt_Canvas>();
    JArray<jint> pixels(4 * 4);
    for (jint i = 0; i < pixels.length(); i++) pixels[i] = (i & 1) ? (jint)0xFFFF0000 : 0;
    bool ok = true;
    try {
        cursors->setCursor(jnew<jext::java_awt_Point>(1, 2), 4, canvas, 4, pixels);
        cursors->setCursor(jnew<jext::java_awt_Point>(), -1, canvas, -1, JArray<jint>());
        cursors->setComponent(canvas, false);
        expect(cursors->component == canvas, "setComponent hides the pointer over the canvas");
        cursors->setComponent(Ref<jext::java_awt_Component>(), true);
        expect(cursors->component == nullptr, "setComponent(reset) lets it go");
    } catch (const jvm::Throwable& t) {
        ok = false;
        std::printf("     %s\n", t.what());
    }
    expect(ok, "cursor requests");
    // As Java: no component is a NullPointerException (SignLink answers it with status 2)
    bool npe = false;
    try {
        cursors->setCursor(jnew<jext::java_awt_Point>(), 4, Ref<jext::java_awt_Component>(), 4, pixels);
    } catch (const jvm::NullPointerException&) {
        npe = true;
    }
    expect(npe, "a cursor for no component throws NullPointerException");

    std::printf("%s\n", failures == 0 ? "PASS" : "FAILED");
    return failures == 0 ? 0 : 1;
}

} // namespace

int main() {
    int code;
    try {
        code = run();
    } catch (const jvm::Throwable& t) {
        std::printf("FATAL: %s\n", t.what());
        code = 1;
    }
    // Leave as the client does (platform::exit): a JVM runs no static destructors
    std::fflush(stdout);
    jvm::runBeforeQuickExit();
    std::_Exit(code);
}
