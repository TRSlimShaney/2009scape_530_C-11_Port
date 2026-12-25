// The platform side of SignLink's full screen and cursor requests (FullScreenManager,
// CursorManager) on SDL's dummy video driver: a display that exists only in memory, so going full
// screen changes no real monitor. There is no Java golden: the AWT calls these stand for have no
// output to compare, so this checks what the client relies on.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#define SDL_MAIN_HANDLED
#include <SDL.h>

#include "jvm/QuickExit.h"
#include "platform/Overlay.h"
#include "platform/Platform.h"
#include "platform/jext.h"
#include "rt4/Buffer.h"
#include "rt4/CursorManager.h"
#include "rt4/FullScreenManager.h"
#include "rt4/Preferences.h"
#include "rt4/ServerList.h"

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

namespace {

int failures = 0;

void expect(bool ok, const std::string& what) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str());
    if (!ok) failures++;
}

// The port menu's input: the game sees nothing pressed while it is open, but does see releases.
void overlay() {
    using platform::Overlay;
    auto key = [](Uint32 type, SDL_Keycode code) {
        SDL_Event e;
        std::memset(&e, 0, sizeof e);
        e.type = type;
        e.key.keysym.sym = code;
        return Overlay::capture(e);
    };
    auto button = [](Uint32 type, int x, int y) {
        SDL_Event e;
        std::memset(&e, 0, sizeof e);
        e.type = type;
        e.button.button = SDL_BUTTON_LEFT;
        e.button.x = x;
        e.button.y = y;
        return Overlay::capture(e);
    };
    Overlay::Input in;
    expect(!key(SDL_KEYDOWN, SDLK_a) && !key(SDL_KEYDOWN, SDLK_ESCAPE) && !button(SDL_MOUSEBUTTONDOWN, 1, 2), "closed: input is the game's");
    expect(key(SDL_KEYDOWN, SDLK_F10) && Overlay::isOpen() && key(SDL_KEYUP, SDLK_F10), "F10 opens it");
    expect(!button(SDL_MOUSEBUTTONUP, 1, 2) && !key(SDL_KEYUP, SDLK_a), "open: releases of what was held are the game's");
    expect(key(SDL_KEYDOWN, SDLK_a) && !Overlay::next(in), "open: other keys go nowhere");
    expect(key(SDL_KEYDOWN, SDLK_DOWN) && Overlay::next(in) && in.kind == Overlay::Input::KEY && in.x == Overlay::DOWN, "open: its keys");
    SDL_Event typed;
    std::memset(&typed, 0, sizeof typed);
    typed.type = SDL_TEXTINPUT;
    std::strcpy(typed.text.text, "a\xC3\xA9.");
    expect(Overlay::capture(typed) && Overlay::next(in) && in.kind == Overlay::Input::TEXT && in.x == 'a' && Overlay::next(in) && in.x == '.' && !Overlay::next(in), "open: ASCII text");
    expect(key(SDL_KEYDOWN, SDLK_BACKSPACE) && Overlay::next(in) && in.kind == Overlay::Input::KEY && in.x == Overlay::ERASE, "open: Backspace");
    expect(button(SDL_MOUSEBUTTONDOWN, 3, 4) && Overlay::next(in) && in.kind == Overlay::Input::CLICK && in.x == 3 && in.y == 4, "open: clicks");
    Overlay::close();
    expect(button(SDL_MOUSEBUTTONUP, 3, 4), "a click that closed it is all its own");
    expect(!key(SDL_KEYDOWN, SDLK_a) && !button(SDL_MOUSEBUTTONDOWN, 1, 2), "closed again");
}

// The preferences file is Java's until one of the port's settings is chosen, and those survive it.
void serverList() {
    using rt4::ServerList;
    ServerList::Server s;
    expect(ServerList::parse(" Home ", " 192.168.1.5 ", "43595", s) && s.name == "Home" && s.toString() == "192.168.1.5:43595", "a server");
    expect(ServerList::parse("", "play.example.org:43600", "43595", s) && s.name == "play.example.org" && s.port == 43600, "a port with the address");
    expect(!ServerList::parse("a", "", "43595", s) && !ServerList::parse("a", "host", "", s) && !ServerList::parse("a", "host", "65536", s)
               && !ServerList::parse("a", "host", "1", s) && !ServerList::parse("a", "http://host", "43595", s) && !ServerList::parse("a", "ho st", "43595", s),
           "not servers");
    std::vector<ServerList::Server> servers;
    jint chosen = 7;
    ServerList::parseFile("# note\r\n\r\nhost.one:43595 First one\r\nnonsense: x\r\n* 10.0.0.2:43644\r\nhost.three Third", servers, chosen);
    expect(servers.size() == 3 && chosen == 1 && servers[0].name == "First one" && servers[1].name == "10.0.0.2" && servers[1].port == 43644
               && servers[2].port == 43595, "the servers' file");
    std::vector<ServerList::Server> again;
    ServerList::parseFile(ServerList::format(servers, chosen), again, chosen);
    expect(again.size() == 3 && chosen == 1 && again[0].name == "First one" && again[2].toString() == "host.three:43595", "written and read back");
    ServerList::parseFile("", again, chosen);
    expect(again.empty() && chosen == ServerList::DEFAULT, "an empty one");
}

void portPreferences() {
    using rt4::Preferences;
    expect(Preferences::encode()->data.length() == 34, "Java's preferences file");
    Preferences::smaa = 2;
    expect(Preferences::encode()->data.length() == 35, "with SMAA");
    Preferences::smaa = -1;
    Preferences::frameLimit = 144;
    Preferences::windowWidth = 1600;
    Preferences::windowHeight = 900;
    Ref<rt4::Buffer> file = Preferences::encode();
    Preferences::frameLimit = Preferences::windowWidth = Preferences::windowHeight = 0;
    expect(file->data.length() == 41 && file->offset == 41, "with the port menu's");
    Preferences::decode(jnew<rt4::Buffer>(file->data));
    expect(Preferences::smaa == -1 && Preferences::frameLimit == 144 && Preferences::windowWidth == 1600 && Preferences::windowHeight == 900,
           "the port menu's settings read back");
    expect(Preferences::textureDetail == 1, "no texture detail in that file");
    Preferences::textureDetail = 4;
    file = Preferences::encode();
    Preferences::textureDetail = 1;
    expect(file->data.length() == 42 && file->offset == 42, "with texture detail");
    Preferences::decode(jnew<rt4::Buffer>(file->data));
    expect(Preferences::textureDetail == 4 && Preferences::frameLimit == 144, "texture detail read back");
    file->data[41] = 9;
    Preferences::decode(jnew<rt4::Buffer>(file->data));
    expect(Preferences::textureDetail == 1, "an unknown texture detail is the original");
    Preferences::frameLimit = Preferences::windowWidth = Preferences::windowHeight = 0;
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

    overlay();
    portPreferences();
    serverList();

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
