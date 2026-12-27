#include "ui/PortMenuPages.h"

#include "client/Client.h"
#include <algorithm>
#include <cctype>

#include "client/GameShell.h"
#include "config/Preferences.h"
#include "config/SeqType.h"
#include "core/MonotonicClock.h"
#include "gamepad/PadSettings.h"
#include "gamepad/PadSky.h"
#include "graphics/GlRenderer.h"
#include "graphics/TextureDetail.h"
#include "net/ServerList.h"
#include "platform/Gamepad.h"
#include "platform/Overlay.h"
#include "platform/Platform.h"
#include "platform/Scaling.h"
#include "platform/Smaa.h"
#include "ui/DisplayMode.h"
#include "ui/PortMenu.h"
#include "ui/SmaaMenu.h"
#include "config/SeqTypeList.h"

namespace rt4 {

namespace {

typedef PortMenuPages Pages;
typedef Pages::Row Row;
typedef std::vector<Row> Rows;
using platform::Gamepad;

const size_t MAX_LABEL = 28, MAX_VALUE = 24;

std::string shortened(const std::string& text, size_t most) { return text.size() <= most ? text : text.substr(0, most - 3) + "..."; }
std::string percent(int value) { return std::to_string(value) + "%"; }
std::string onOff(bool isOn) { return isOn ? "On" : "Off"; }
std::string nameOf(const Pages::Size& size) { return std::to_string(size.width) + " x " + std::to_string(size.height); }

// The next of count values, or the previous one, around
int step(int value, int by, int count) { return (value + by + count) % count; }

// Where value is in a list from small to large, or what comes after it
template <typename List> int placeOf(const List& values, int value) {
    const auto last = std::end(values) - 1;
    return (int)(std::lower_bound(std::begin(values), last, value) - std::begin(values));
}

void leadsTo(Row& row, Pages::Page page) {
    row.follow = [page] { theClient().portMenuPages.open(page); };
}

void addBack(Rows& rows, const std::string& label, const std::string& hint = "") {
    rows.push_back(Row(label, "", hint));
    rows.back().choose = [] { theClient().portMenuPages.back(); };
}

// ---- The settings ------------------------------------------------------------------------------

Row smaaRow() {
    std::string preset = platform::Smaa::name(platform::Smaa::preset());
    preset[0] = (char)std::toupper((unsigned char)preset[0]);
    Row row("SMAA anti-aliasing", !theClient().gl.enabled ? "High Detail only" : theClient().smaaMenu.supported() ? preset : "Not supported", "Smooths the edges of the 3D view");
    row.isUsable = theClient().smaaMenu.supported();
    row.change = [](int by) { theClient().smaaMenu.set((platform::Smaa::Preset)step(platform::Smaa::preset(), by, platform::Smaa::ULTRA + 1)); };
    return row;
}

Row textureRow() {
    const int detail = theClient().preferences.textureDetail;  // 1, 2 or 4
    std::string value = "High Detail only";
    if (theClient().gl.enabled) {
        value = detail == 1 ? "Original" : std::to_string(detail) + "x (FSR)";
        if (detail != 1 && theClient().textureDetail.percentage() < 100) value += " - " + percent(theClient().textureDetail.percentage());
    }
    Row row("Texture detail", value, "Sharper textures up close, kept on disk once made");
    row.isUsable = theClient().gl.enabled;
    row.change = [detail](int by) {
        theClient().preferences.textureDetail = 1 << step(detail / 2, by, 3);
        theClient().textureDetail.apply();
        theClient().preferences.write();
    };
    return row;
}

Row scalingRow() {
    Row row("SD picture", theClient().gl.enabled ? "Standard Detail only" : theClient().preferences.sdScaling ? "Fits the window" : "Original size", "Fits the window: enlarged with sharp-bilinear");
    row.isUsable = !theClient().gl.enabled;
    row.change = [](int) {
        theClient().preferences.sdScaling = !theClient().preferences.sdScaling;
        platform::Scaling::enable(theClient().preferences.sdScaling);
        theClient().preferences.write();
    };
    return row;
}

Row hudRow() {
    static const int SCALES[] = {100, 110, 125, 150, 175, 200, 225, 250, 300, 350, 400};
    const double most = GameShell::hudScaleLimit(theClient().frameWidth, theClient().frameHeight) * 100.0;
    std::vector<int> scales;  // that the window has room for
    for (int scale : SCALES) if (scale == 100 || scale <= most) scales.push_back(scale);

    const bool isResizable = theClient().gl.enabled && theClient().displayMode.getWindowMode() >= 2, hasRoom = scales.size() > 1;
    Row row("HUD scale", !theClient().gl.enabled ? "High Detail only" : !isResizable ? "Resizable only" : !hasRoom ? "Needs a larger window" : percent(std::min(theClient().preferences.hudScale, (int)most)),
            "Larger interfaces and text; the scene keeps its detail");
    row.isUsable = isResizable && hasRoom;
    row.change = [scales](int by) {
        int at = placeOf(scales, theClient().preferences.hudScale);
        // from a saved scale the window has no room for, left leads to the largest it has
        if (theClient().preferences.hudScale > scales.back() && by < 0) at++;
        theClient().preferences.hudScale = scales[step(at, by, (int)scales.size())];
        theClient().updateCanvasSize();
        theClient().displayMode.canvasReplaceTime = MonotonicClock::currentTimeMillis() + 500;  // as for a new window size
        theClient().preferences.write();
    };
    return row;
}

Row animationRow() {
    const int tweening = theClient().seqTypes.tweening();  // which ::tween changes too
    Row row("Animation smoothing", tweening == SeqType::ALL ? "All" : tweening == SeqType::GAME ? "Game's own" : "Off",
            tweening == SeqType::ALL ? "Every animation is blended between its frames"
            : tweening == SeqType::GAME ? "Only the animations the game marks for it" : "Animations step from frame to frame");
    row.change = [tweening](int by) {
        theClient().preferences.tweening = step(tweening, by, 3);
        theClient().seqTypes.setTweening(theClient().preferences.tweening);
        theClient().preferences.write();
    };
    return row;
}

Row motionRow() {
    Row row("Smooth movement", theClient().preferences.smoothMotion ? "On" : "Off",
            theClient().preferences.smoothMotion ? "People and the camera move in every frame" : "They move 50 times a second, as in the original");
    row.change = [](int) {
        theClient().preferences.smoothMotion = !theClient().preferences.smoothMotion;
        theClient().preferences.write();
    };
    return row;
}

Row frameLimitRow() {
    static const int LIMITS[] = {0, 30, 60, 75, 100, 120, 144, 165, 240, PortMenu::UNLIMITED};  // 0: the display's rate
    const int limit = theClient().preferences.frameLimit;
    Row row("Frame rate limit", limit == 0 ? "Display (" + std::to_string(GameShell::displayFps()) + ")" : limit == PortMenu::UNLIMITED ? "Unlimited" : std::to_string(limit),
            "The most frames drawn each second");
    row.change = [limit](int by) {
        theClient().preferences.frameLimit = LIMITS[step(placeOf(LIMITS, limit), by, (int)(sizeof LIMITS / sizeof *LIMITS))];
        theClient().configureTargetFPS();
        theClient().preferences.write();
    };
    return row;
}

Rows settingsRows() {
    Rows rows = {smaaRow(), textureRow(), scalingRow(), hudRow(), animationRow(), motionRow(), frameLimitRow()};

    rows.push_back(Row("Window size", theClient().portMenuPages.isFullScreen() ? "Full screen" : nameOf(theClient().portMenuPages.windowSize()), "Enter: choose a size"));
    rows.back().isUsable = !theClient().portMenuPages.isFullScreen();
    leadsTo(rows.back(), Pages::WINDOW_SIZE);

    const int server = theClient().servers.chosen();
    const std::string name = server == ServerList::DEFAULT ? "Default" : theClient().servers.servers()[(size_t)server].name;
    rows.push_back(Row("Server", theClient().servers.restartNeeded() ? "After a restart" : shortened(name, MAX_VALUE), "Enter: choose or add a server"));
    leadsTo(rows.back(), Pages::SERVERS);

    rows.push_back(Row("Gamepad", Gamepad::connected() ? "Connected" : "Not connected", "Enter: sticks, camera, buttons"));
    leadsTo(rows.back(), Pages::GAMEPAD);

    addBack(rows, "Close");
    return rows;
}

// ---- The window's sizes ------------------------------------------------------------------------

Rows sizeRows() {
    static const Pages::Size SIZES[] = {{765, 503}, {1024, 768}, {1280, 720}, {1280, 960}, {1366, 768}, {1600, 900}, {1920, 1080}, {2560, 1440}, {3440, 1440}, {3840, 2160}};
    const Pages::Size now = theClient().portMenuPages.windowSize();
    int width = 0, height = 0;
    platform::displayArea(width, height);
    Rows rows;
    for (const Pages::Size& size : SIZES) {
        if (size.width > width || size.height > height) continue;
        rows.push_back(Row(nameOf(size), size.width == now.width && size.height == now.height ? "Current" : "", "Enter: use this size"));
        rows.back().choose = [size] {
            theClient().preferences.windowWidth = size.width;
            theClient().preferences.windowHeight = size.height;
            theClient().mainWindow->setSize(size.width, size.height);
            theClient().preferences.write();
        };
    }
    addBack(rows, "Back");
    return rows;
}

// ---- The servers -------------------------------------------------------------------------------

} // namespace

struct PortMenuPages::Hidden {
    int leftAt[6] = {};  // the row that led on to another page, for each page
    int edited = ServerList::DEFAULT;  // which server; DEFAULT for a new one
    Pages::Field name = {"", 40, [](char) { return true; }};
    Pages::Field address = {"", 260, [](char c) { return c != ' '; }};
    Pages::Field port = {"", 5, [](char c) { return c >= '0' && c <= '9'; }};
};

namespace {

typedef PortMenuPages::Hidden Hidden;

void editServer(Hidden& my, int server) {
    my.edited = server;
    const bool isNew = server == ServerList::DEFAULT;
    my.name.text = isNew ? "" : theClient().servers.servers()[(size_t)server].name;
    my.address.text = isNew ? "" : theClient().servers.servers()[(size_t)server].address;
    my.port.text = isNew ? "43595" : std::to_string(theClient().servers.servers()[(size_t)server].port);
    theClient().portMenuPages.open(Pages::EDIT_SERVER);
}

Row serverRow(int server, const std::string& name, const ServerList::Server& address, const std::string& hint) {
    Row row((server == theClient().servers.chosen() ? "* " : "") + name, shortened(address.toString(), MAX_VALUE), hint);
    row.choose = [server] {
        theClient().servers.choose(server);
        if (theClient().servers.restartNeeded()) theClient().portMenuPages.row = (int)theClient().portMenuPages.rows().size() - 2;  // the row that does it
    };
    return row;
}

Rows serverRows(Hidden& my) {
    Rows rows = {serverRow(ServerList::DEFAULT, "Default", theClient().servers.defaultServer(), "Enter: use it. From config.json, or built in")};
    const std::vector<ServerList::Server>& servers = theClient().servers.servers();
    for (int i = 0; i < (int)servers.size(); i++) {
        rows.push_back(serverRow(i, shortened(servers[i].name, MAX_LABEL - 2), servers[i], "Enter: use it    Right: change or remove it"));
        rows.back().follow = [i, &my] { editServer(my, i); };
    }
    rows.push_back(Row("Add a server", "", "Its address and port"));
    rows.back().follow = [&my] { editServer(my, ServerList::DEFAULT); };
    if (theClient().servers.restartNeeded()) {
        rows.push_back(Row("Restart now to switch", "", "Closes the game and starts it on the server chosen"));
        rows.back().choose = [] {
            platform::restartOnExit();
            platform::Overlay::close();
            theClient().leave();
        };
    }
    addBack(rows, "Back", "* is the server in use");
    return rows;
}

Row fieldRow(const std::string& label, Pages::Field& field, const std::string& hint) {
    Row row(label, field.text, hint);
    row.field = &field;
    row.choose = [] { theClient().portMenuPages.row = theClient().portMenuPages.rows()[theClient().portMenuPages.row + 1].isUsable ? theClient().portMenuPages.row + 1 : 0; };  // on to the next
    return row;
}

Rows editRows(Hidden& my) {
    ServerList::Server server;
    const bool isGood = ServerList::parse(my.name.text, my.address.text, my.port.text, server);
    Rows rows = {fieldRow("Name", my.name, "Type a name, or leave it empty"), fieldRow("Address", my.address, "Type or paste (Ctrl+V) an IP address or a host name"),
                 fieldRow("Port", my.port, "43594 + the server's world: 43595 for world 1")};
    rows.push_back(Row("Save", isGood ? "" : my.address.text.empty() ? "Needs an address" : "Check address and port", "Keeps it in the list"));
    rows.back().isUsable = isGood;
    rows.back().choose = [server, &my] {
        const int place = my.edited == ServerList::DEFAULT ? (int)theClient().servers.servers().size() : my.edited;
        theClient().servers.put(my.edited, server);
        theClient().portMenuPages.open(Pages::SERVERS);
        theClient().portMenuPages.row = place + 1;
    };
    if (my.edited != ServerList::DEFAULT) {
        rows.push_back(Row("Remove", "", "Takes it off the list"));
        rows.back().choose = [&my] {
            theClient().servers.remove(my.edited);
            theClient().portMenuPages.open(Pages::SERVERS);
        };
    }
    addBack(rows, "Cancel");
    return rows;
}

// ---- The gamepad -------------------------------------------------------------------------------

// A row that changes something of the controller's settings, which are then saved
Row padRow(const std::string& label, const std::string& value, const std::string& hint, const std::function<void(PadSettings::Values&, int)>& change) {
    Row row(label, value, hint);
    row.change = [change](int by) {
        change(theClient().padSettings.now(), by);
        theClient().padSettings.save();
    };
    return row;
}

// Something the port does by itself. isFor: with the way the left stick is set now
Row automaticRow(const std::string& label, bool isOn, bool isFor, const std::string& otherwise, const std::string& hint, const std::function<void(PadSettings::Values&, int)>& change) {
    const bool isPublic = theClient().servers.isPublic();
    Row row = padRow(label, isPublic ? "Off on this server" : isFor ? onOff(isOn) : otherwise, isPublic ? "For 2009scape's public servers, or one not known yet" : hint, change);
    row.isUsable = isFor && !isPublic;
    return row;
}

Rows padRows() {
    typedef PadSettings::Values Values;
    const Values& now = theClient().padSettings.now();
    Rows rows = {
        padRow("Left stick", now.sky ? "Sky cursor" : "Walks", now.sky ? "Moves a marker over the ground, to act from there" : "Walks the way it is pushed", [](Values&, int) { theClient().padSky.toggle(); }),
        automaticRow("Open doors", now.doors, !now.sky, "Walking only", "Walking into a closed door or gate opens it", [](Values& v, int) { v.doors = !v.doors; }),
        automaticRow("Action queue", now.queue, now.sky, "Sky cursor only", "What you choose while busy waits its turn", [](Values& v, int) { v.queue = !v.queue; }),
        padRow("Camera speed", percent(now.cameraSpeed), "Of the right stick", [](Values& v, int by) { v.cameraSpeed = std::max(25, std::min(300, v.cameraSpeed + by * 25)); }),
        padRow("Invert camera tilt", onOff(now.invertTilt), "On: up looks down", [](Values& v, int) { v.invertTilt = !v.invertTilt; }),
        padRow("Stick dead zone", percent(now.deadZone), "Larger if something moves with the sticks let go", [](Values& v, int by) { v.deadZone = std::max(5, std::min(50, v.deadZone + by * 5)); }),
        padRow("Vibration", onOff(now.vibration), "When you are hurt", [](Values& v, int) {
            v.vibration = !v.vibration;
            if (v.vibration) Gamepad::rumble(0.6f, 200);
        }),
    };
    rows.push_back(Row("Buttons", "", "Enter: choose which button does what"));
    leadsTo(rows.back(), Pages::BUTTONS);
    addBack(rows, "Back");
    return rows;
}

Rows buttonRows() {
    static const struct { Gamepad::Button button; const char* use; } USES[] = {
        {Gamepad::A, "Use, choose"}, {Gamepad::B, "Cancel, back"}, {Gamepad::X, "More options"}, {Gamepad::Y, "Items"}, {Gamepad::LB, "Previous target"},
        {Gamepad::RB, "Next target"}, {Gamepad::LT, "Side tabs"}, {Gamepad::RT, "Run or walk"}, {Gamepad::VIEW, "World map, chat"}, {Gamepad::LS, "Walk or sky cursor"},
        {Gamepad::RS, "Look north"}};
    Rows rows;
    for (const auto& one : USES) {
        const Gamepad::Button button = one.button;
        rows.push_back(padRow(one.use, Gamepad::nameOf(button), "Left, right: another button, which trades places",
                              [button](PadSettings::Values& v, int by) { PadSettings::stepButton(v, button, by); }));
    }
    rows.push_back(Row("As they were", "", "Enter: every button back to its own"));
    rows.back().choose = [] {
        const PadSettings::Values usual;
        std::copy(usual.buttons, usual.buttons + Gamepad::BUTTONS, theClient().padSettings.now().buttons);
        theClient().padSettings.save();
    };
    addBack(rows, "Back");
    return rows;
}

} // namespace

PortMenuPages::PortMenuPages() : hidden(new Hidden()) {}
PortMenuPages::~PortMenuPages() = default;

// ---- Going from one to another -----------------------------------------------------------------

std::vector<Row> PortMenuPages::rows() {
    Hidden& my = *hidden;
    switch (page) {
    case WINDOW_SIZE: return sizeRows();
    case SERVERS: return serverRows(my);
    case EDIT_SERVER: return editRows(my);
    case GAMEPAD: return padRows();
    case BUTTONS: return buttonRows();
    default: return settingsRows();
    }
}

std::string PortMenuPages::title() {
    Hidden& my = *hidden;
    switch (page) {
    case WINDOW_SIZE: return "Window size";
    case SERVERS: return "Server";
    case EDIT_SERVER: return my.edited == ServerList::DEFAULT ? "Add a server" : "Change a server";
    case GAMEPAD: return "Gamepad";
    case BUTTONS: return "Gamepad buttons";
    default: return "Port settings";
    }
}

void PortMenuPages::open(Page newPage) {
    Hidden& my = *hidden;
    my.leftAt[page] = row;
    page = newPage;
    row = 0;
    if (page == SERVERS) row = theClient().servers.chosen() + 1;  // the default is first
    if (page != WINDOW_SIZE) return;
    const Rows sizes = rows();
    for (size_t i = 0; i < sizes.size(); i++) if (!sizes[i].value.empty()) row = (int)i;  // the current one
}

void PortMenuPages::back() {
    Hidden& my = *hidden;
    if (page == SETTINGS) return platform::Overlay::close();
    if (page == EDIT_SERVER) return open(SERVERS);
    page = page == BUTTONS ? GAMEPAD : SETTINGS;
    row = my.leftAt[page];
}

bool PortMenuPages::isFullScreen() { return theClient().fullScreenWindow != nullptr; }

PortMenuPages::Size PortMenuPages::windowSize() {
    const platform::Window::Size size = theClient().window()->size();
    return Size{size.width, size.height};
}

} // namespace rt4
