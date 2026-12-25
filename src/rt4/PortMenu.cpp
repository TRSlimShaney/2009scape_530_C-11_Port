// See PortMenu.h.
#include "rt4/PortMenu.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <string>
#include <vector>
#include "platform/Gamepad.h"
#include "platform/Overlay.h"
#include "platform/Platform.h"
#include "platform/Scaling.h"
#include "platform/Smaa.h"
#include "platform/Text.h"
#include "rt4/DisplayMode.h"
#include "rt4/GameShell.h"
#include "rt4/GlRenderer.h"
#include "rt4/MonotonicClock.h"
#include "rt4/PadSettings.h"
#include "rt4/PadSky.h"
#include "rt4/Preferences.h"
#include "rt4/SeqType.h"
#include "rt4/ServerList.h"
#include "rt4/SignLink.h"
#include "rt4/SmaaMenu.h"
#include "rt4/TextureDetail.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

constexpr jint PortMenu::UNLIMITED;

namespace {

using platform::Gamepad;
using platform::Overlay;

struct Size { int width, height; };

const jint LIMITS[] = {0, 30, 60, 75, 100, 120, 144, 165, 240, PortMenu::UNLIMITED};  // 0: the display's rate
const Size SIZES[] = {{765, 503}, {1024, 768}, {1280, 720}, {1280, 960}, {1366, 768}, {1600, 900},
                      {1920, 1080}, {2560, 1440}, {3440, 1440}, {3840, 2160}};

const jint HUD_SCALES[] = {100, 110, 125, 150, 175, 200, 225, 250, 300, 350, 400};

enum SettingsRow { SMAA, TEXTURES, SCALING, HUD, ANIMATION, LIMIT, SIZE, SERVER, GAMEPAD };  // in the order of rows()
enum PadRow { STICK, QUEUE, CAMERA_SPEED, INVERT_TILT, DEAD_ZONE, VIBRATION, BUTTONS };
enum Page { GAMEPAD_PAGE, BUTTONS_PAGE, SETTINGS, WINDOW_SIZE, SERVERS, EDIT_SERVER };
struct Use { Gamepad::Button button; const char* name; };
const Use USES[] = {{Gamepad::A, "Use, choose"}, {Gamepad::B, "Cancel, back"}, {Gamepad::X, "More options"}, {Gamepad::Y, "Items"},
                    {Gamepad::LB, "Previous target"}, {Gamepad::RB, "Next target"}, {Gamepad::LT, "Side tabs"}, {Gamepad::RT, "Run or walk"},
                    {Gamepad::VIEW, "World map, chat"}, {Gamepad::LS, "Walk or sky cursor"}, {Gamepad::RS, "Look north"}};
const int USE_COUNT = (int)(sizeof USES / sizeof *USES);

enum Action { NONE, USE_SERVER, ADD_SERVER, RESTART, EDIT_NAME, EDIT_ADDRESS, EDIT_PORT, SAVE_SERVER, REMOVE_SERVER };

struct Row {
    std::string label, value, hint;
    bool usable, steps, opens;  // steps: left and right change it. opens: leads to a page
    Action action;  // the server pages'
    int server;     // USE_SERVER's
};

Page s_page = SETTINGS;
int s_row = 0;
bool s_wasOpen = false;
int s_server = ServerList::DEFAULT;              // the one being changed; DEFAULT for a new one
std::string s_name, s_address, s_port;           // as typed
std::string s_drawn;  // what the picture shows, to draw it only when that changes
// where the rows are in the window, for the mouse
int s_left, s_right, s_valueX, s_top, s_rowHeight;

bool fullScreen() { return GameShell::fullScreenFrame != nullptr; }

Size windowSize() {
    jvm::Ref<jext::java_awt_Dimension> d = fullScreen() ? GameShell::fullScreenFrame->getSize() : GameShell::frame->getSize();
    return Size{d->width, d->height};
}

std::string text(const Size& s) { return std::to_string(s.width) + " x " + std::to_string(s.height); }

// The HUD's scales the window has room for.
std::vector<jint> hudScales() {
    std::vector<jint> r;
    const jdouble most = GameShell::hudScaleLimit(GameShell::frameWidth, GameShell::frameHeight) * 100.0;
    for (jint s : HUD_SCALES)
        if (s == 100 || s <= most) r.push_back(s);
    return r;
}

// The sizes that fit the display.
std::vector<Size> sizes() {
    int width = 0, height = 0;
    platform::displayArea(width, height);
    std::vector<Size> r;
    for (const Size& s : SIZES)
        if (s.width <= width && s.height <= height) r.push_back(s);
    return r;
}

// At most so many characters: the first ones, or the last for what is being typed.
std::string cut(const std::string& s, size_t most, bool last = false) {
    if (s.size() <= most) return s;
    return last ? s.substr(s.size() - most) : s.substr(0, most - 3) + "...";
}

const size_t LABEL = 28, VALUE_TEXT = 24;

std::string* field(Action action) {
    return action == EDIT_NAME ? &s_name : action == EDIT_ADDRESS ? &s_address : action == EDIT_PORT ? &s_port : nullptr;
}

std::vector<Row> serverRows() {
    std::vector<Row> r;
    const jint chosen = ServerList::chosen();
    auto mark = [chosen](jint i) { return i == chosen ? std::string("* ") : std::string(); };
    r.push_back(Row{mark(ServerList::DEFAULT) + "Default", cut(ServerList::defaultServer().toString(), VALUE_TEXT), "Enter: use it. From config.json, or built in",
                    true, false, false, USE_SERVER, ServerList::DEFAULT});
    const std::vector<ServerList::Server>& servers = ServerList::servers();
    for (size_t i = 0; i < servers.size(); i++)
        r.push_back(Row{mark((jint)i) + cut(servers[i].name, LABEL - 2), cut(servers[i].toString(), VALUE_TEXT), "Enter: use it    Right: change or remove it",
                        true, false, true, USE_SERVER, (int)i});
    r.push_back(Row{"Add a server", "", "Its address and port", true, false, true, ADD_SERVER, 0});
    if (ServerList::restartNeeded())
        r.push_back(Row{"Restart now to switch", "", "Closes the game and starts it on the server chosen", true, false, false, RESTART, 0});
    r.push_back(Row{"Back", "", "* is the server in use", true, false, false, NONE, 0});
    return r;
}

std::vector<Row> editRows() {
    std::vector<Row> r;
    ServerList::Server server;
    const bool good = ServerList::parse(s_name, s_address, s_port, server);
    r.push_back(Row{"Name", s_name, "Type a name, or leave it empty", true, false, false, EDIT_NAME, 0});
    r.push_back(Row{"Address", s_address, "Type or paste (Ctrl+V) an IP address or a host name", true, false, false, EDIT_ADDRESS, 0});
    r.push_back(Row{"Port", s_port, "43594 + the server's world: 43595 for world 1", true, false, false, EDIT_PORT, 0});
    r.push_back(Row{"Save", good ? "" : s_address.empty() ? "Needs an address" : "Check address and port", "Keeps it in the list", good, false, false, SAVE_SERVER, 0});
    if (s_server != ServerList::DEFAULT) r.push_back(Row{"Remove", "", "Takes it off the list", true, false, false, REMOVE_SERVER, 0});
    r.push_back(Row{"Cancel", "", "", true, false, false, NONE, 0});
    return r;
}

std::vector<Row> padRows() {
    std::vector<Row> r;
    const PadSettings::Values& v = PadSettings::now();
    auto onOff = [](bool on) { return std::string(on ? "On" : "Off"); };
    r.push_back(Row{"Left stick", v.sky ? "Sky cursor" : "Walks", v.sky ? "Moves a marker over the ground, to act from there" : "Walks the way it is pushed", true, true, false, NONE, 0});
    r.push_back(Row{"Action queue", v.sky ? onOff(v.queue) : "Sky cursor only", "What you choose while busy waits its turn", v.sky, true, false, NONE, 0});
    r.push_back(Row{"Camera speed", std::to_string(v.cameraSpeed) + "%", "Of the right stick", true, true, false, NONE, 0});
    r.push_back(Row{"Invert camera tilt", onOff(v.invertTilt), "On: up looks down", true, true, false, NONE, 0});
    r.push_back(Row{"Stick dead zone", std::to_string(v.deadZone) + "%", "Larger if something moves with the sticks let go", true, true, false, NONE, 0});
    r.push_back(Row{"Vibration", onOff(v.vibration), "When you are hurt", true, true, false, NONE, 0});
    r.push_back(Row{"Buttons", "", "Enter: choose which button does what", true, false, true, NONE, 0});
    r.push_back(Row{"Back", "", "", true, false, false, NONE, 0});
    return r;
}

std::vector<Row> buttonRows() {
    std::vector<Row> r;
    for (const Use& u : USES)
        r.push_back(Row{u.name, Gamepad::nameOf(u.button), "Left, right: another button, which trades places", true, true, false, NONE, 0});
    r.push_back(Row{"As they were", "", "Enter: every button back to its own", true, false, false, NONE, 0});
    r.push_back(Row{"Back", "", "", true, false, false, NONE, 0});
    return r;
}

std::vector<Row> rows() {
    std::vector<Row> r;
    if (s_page == GAMEPAD_PAGE) return padRows();
    if (s_page == BUTTONS_PAGE) return buttonRows();
    if (s_page == SERVERS) return serverRows();
    if (s_page == EDIT_SERVER) return editRows();
    if (s_page == WINDOW_SIZE) {
        const Size now = windowSize();
        for (const Size& s : sizes())
            r.push_back(Row{text(s), s.width == now.width && s.height == now.height ? "Current" : "", "Enter: use this size", true, false, false, NONE, 0});
        r.push_back(Row{"Back", "", "", true, false, false, NONE, 0});
        return r;
    }
    std::string smaa = platform::Smaa::name(platform::Smaa::preset());
    smaa[0] = (char)std::toupper((unsigned char)smaa[0]);
    const bool hd = GlRenderer::enabled, can = SmaaMenu::supported();
    r.push_back(Row{"SMAA anti-aliasing", !hd ? "High Detail only" : can ? smaa : "Not supported",
                    "Smooths the edges of the 3D view", can, true, false, NONE, 0});
    std::string detail = "High Detail only";
    if (hd) {
        detail = Preferences::textureDetail == 1 ? "Original" : std::to_string(Preferences::textureDetail) + "x (FSR)";
        if (Preferences::textureDetail != 1 && TextureDetail::percentage() < 100) detail += " - " + std::to_string(TextureDetail::percentage()) + "%";
    }
    r.push_back(Row{"Texture detail", detail, "Sharper textures up close, kept on disk once made", hd, true, false, NONE, 0});
    r.push_back(Row{"SD picture", hd ? "Standard Detail only" : Preferences::sdScaling ? "Fits the window" : "Original size",
                    "Fits the window: enlarged with sharp-bilinear", !hd, true, false, NONE, 0});
    const bool resizable = hd && DisplayMode::getWindowMode() >= 2, room = hudScales().size() > 1;
    r.push_back(Row{"HUD scale", !hd ? "High Detail only" : !resizable ? "Resizable only" : !room ? "Needs a larger window" : std::to_string(std::min(Preferences::hudScale, (jint)(GameShell::hudScaleLimit(GameShell::frameWidth, GameShell::frameHeight) * 100.0))) + "%",
                    "Larger interfaces and text; the scene keeps its detail", resizable && room, true, false, NONE, 0});
    const jint tweening = SeqType::tweening();  // ::tween changes it too
    r.push_back(Row{"Animation smoothing", tweening == SeqType::ALL ? "All" : tweening == SeqType::GAME ? "Game's own" : "Off",
                    tweening == SeqType::ALL ? "Every animation is blended between its frames" : tweening == SeqType::GAME ? "Only the animations the game marks for it" : "Animations step from frame to frame",
                    true, true, false, NONE, 0});
    std::string limit = std::to_string(Preferences::frameLimit);
    if (Preferences::frameLimit == 0) limit = "Display (" + std::to_string(GameShell::displayFps()) + ")";
    if (Preferences::frameLimit == PortMenu::UNLIMITED) limit = "Unlimited";
    r.push_back(Row{"Frame rate limit", limit, "The most frames drawn each second", true, true, false, NONE, 0});
    r.push_back(Row{"Window size", fullScreen() ? "Full screen" : text(windowSize()), "Enter: choose a size", !fullScreen(), false, true, NONE, 0});
    const std::string server = ServerList::chosen() == ServerList::DEFAULT ? "Default" : ServerList::servers()[(size_t)ServerList::chosen()].name;
    r.push_back(Row{"Server", ServerList::restartNeeded() ? "After a restart" : cut(server, VALUE_TEXT), "Enter: choose or add a server", true, false, true, NONE, 0});
    r.push_back(Row{"Gamepad", Gamepad::connected() ? "Connected" : "Not connected", "Enter: sticks, camera, buttons", true, false, true, NONE, 0});
    r.push_back(Row{"Close", "", "", true, false, false, NONE, 0});
    return r;
}

void open(Page page) {
    s_page = page;
    s_row = 0;
    if (page == WINDOW_SIZE) {
        const std::vector<Row> r = rows();
        for (size_t i = 0; i < r.size(); i++)
            if (!r[i].value.empty()) s_row = (int)i;
    } else if (page == SERVERS) {
        s_row = ServerList::chosen() + 1;  // the default is first
    }
}

void back() {
    if (s_page == SETTINGS) {
        Overlay::close();
        return;
    }
    if (s_page == EDIT_SERVER) {
        open(SERVERS);
        return;
    }
    if (s_page == BUTTONS_PAGE) {
        open(GAMEPAD_PAGE);
        s_row = BUTTONS;
        return;
    }
    s_row = s_page == SERVERS ? SERVER : s_page == GAMEPAD_PAGE ? GAMEPAD : SIZE;
    s_page = SETTINGS;
}

void stepPad(int by) {
    PadSettings::Values& v = PadSettings::now();
    if (s_page == BUTTONS_PAGE) {
        PadSettings::stepButton(v, USES[s_row].button, by);
    } else if (s_row == STICK) {
        PadSky::toggle();
    } else if (s_row == QUEUE) {
        v.queue = !v.queue;
    } else if (s_row == CAMERA_SPEED) {
        v.cameraSpeed = std::max(25, std::min(300, v.cameraSpeed + by * 25));
    } else if (s_row == INVERT_TILT) {
        v.invertTilt = !v.invertTilt;
    } else if (s_row == DEAD_ZONE) {
        v.deadZone = std::max(5, std::min(50, v.deadZone + by * 5));
    } else if (s_row == VIBRATION) {
        v.vibration = !v.vibration;
        if (v.vibration) Gamepad::rumble(0.6f, 200);
    }
    PadSettings::save();
}

void step(int by) {
    if (s_page == GAMEPAD_PAGE || s_page == BUTTONS_PAGE) {
        stepPad(by);
        return;
    }
    if (s_row == SMAA) {
        const int count = platform::Smaa::ULTRA + 1;
        SmaaMenu::set((platform::Smaa::Preset)((platform::Smaa::preset() + by + count) % count));
    } else if (s_row == TEXTURES) {
        const int at = Preferences::textureDetail / 2;  // 1, 2, 4 -> 0, 1, 2
        Preferences::textureDetail = 1 << ((at + by + 3) % 3);
        TextureDetail::apply();
        Preferences::write(GameShell::signLink);
    } else if (s_row == SCALING) {
        Preferences::sdScaling = !Preferences::sdScaling;
        platform::Scaling::enable(Preferences::sdScaling);
        Preferences::write(GameShell::signLink);
    } else if (s_row == HUD) {
        const std::vector<jint> scales = hudScales();
        int at = 0;
        while (at < (int)scales.size() - 1 && scales[at] < Preferences::hudScale) at++;
        // from a saved scale the window has no room for, left leads to the largest it has
        if (Preferences::hudScale > scales.back() && by < 0) at++;
        Preferences::hudScale = scales[(at + by + scales.size()) % scales.size()];
        GameShell::updateCanvasSize();
        DisplayMode::canvasReplaceTime = MonotonicClock::currentTimeMillis() + INT64_C(500);  // as for a new window size
        Preferences::write(GameShell::signLink);
    } else if (s_row == ANIMATION) {
        Preferences::tweening = (SeqType::tweening() + by + 3) % 3;
        SeqType::setTweening(Preferences::tweening);
        Preferences::write(GameShell::signLink);
    } else if (s_row == LIMIT) {
        const int count = (int)(sizeof LIMITS / sizeof *LIMITS);
        int at = 0;
        while (at < count - 1 && LIMITS[at] < Preferences::frameLimit) at++;
        Preferences::frameLimit = LIMITS[(at + by + count) % count];
        GameShell::instance->configureTargetFPS();
        Preferences::write(GameShell::signLink);
    }
}

void edit(int server) {
    s_server = server;
    const bool added = server == ServerList::DEFAULT;
    s_name = added ? "" : ServerList::servers()[(size_t)server].name;
    s_address = added ? "" : ServerList::servers()[(size_t)server].address;
    s_port = added ? "43595" : std::to_string(ServerList::servers()[(size_t)server].port);
    open(EDIT_SERVER);
}

// Enter on the server pages.
void chooseServer(const Row& row) {
    switch (row.action) {
        case USE_SERVER:
            ServerList::choose(row.server);
            if (ServerList::restartNeeded()) s_row = (int)rows().size() - 2;  // the row that does it
            break;
        case ADD_SERVER:
            edit(ServerList::DEFAULT);
            break;
        case RESTART:
            platform::restartOnExit();
            Overlay::close();
            GameShell::killTime = 1;  // leaves as closing the window does
            break;
        case SAVE_SERVER: {
            ServerList::Server server;
            if (!ServerList::parse(s_name, s_address, s_port, server)) break;
            const int at = s_server == ServerList::DEFAULT ? (int)ServerList::servers().size() : s_server;
            ServerList::put(s_server, server);
            open(SERVERS);
            s_row = at + 1;
            break;
        }
        case REMOVE_SERVER:
            ServerList::remove(s_server);
            open(SERVERS);
            break;
        case NONE:
            back();
            break;
        default:  // a field: on to the next
            s_row++;
            if (!rows()[s_row].usable) s_row = 0;
            break;
    }
}

void type(char c) {
    const Action action = rows()[s_row].action;
    std::string* text = s_page == EDIT_SERVER ? field(action) : nullptr;
    if (!text) return;
    if (action == EDIT_PORT ? c >= '0' && c <= '9' && text->size() < 5 : action == EDIT_ADDRESS ? c != ' ' && text->size() < 260 : text->size() < 40) *text += c;
}

void erase() {
    std::string* text = s_page == EDIT_SERVER ? field(rows()[s_row].action) : nullptr;
    if (!text) {
        if (s_page != EDIT_SERVER) back();
    } else if (!text->empty()) {
        text->pop_back();
    }
}

// Right, or a click on the arrow, of a row that leads to a page.
void follow(const Row& row) {
    if (row.action == USE_SERVER) edit(row.server);
    else if (row.action == ADD_SERVER) edit(ServerList::DEFAULT);
    else if (s_page == GAMEPAD_PAGE) open(BUTTONS_PAGE);
    else open(s_row == SERVER ? SERVERS : s_row == GAMEPAD ? GAMEPAD_PAGE : WINDOW_SIZE);
}

// Enter, or a click on the row.
void choose() {
    const std::vector<Row> r = rows();
    const Row& row = r[s_row];
    if (!row.usable) return;
    if (s_page == SERVERS || s_page == EDIT_SERVER) {
        chooseServer(row);
    } else if (row.steps) {
        step(1);
    } else if (row.opens) {
        follow(row);
    } else if (s_row == (int)r.size() - 1) {
        back();
    } else if (s_page == BUTTONS_PAGE) {
        const PadSettings::Values usual;
        std::copy(usual.buttons, usual.buttons + Gamepad::BUTTONS, PadSettings::now().buttons);
        PadSettings::save();
    } else {
        const Size s = sizes()[s_row];
        Preferences::windowWidth = s.width;
        Preferences::windowHeight = s.height;
        GameShell::frame->setSize(s.width, s.height);
        Preferences::write(GameShell::signLink);
    }
}

void move(int by) {
    const std::vector<Row> r = rows();
    for (int i = 0, at = s_row; i < (int)r.size(); i++) {
        at = (at + by + (int)r.size()) % (int)r.size();
        if (!r[at].usable) continue;
        s_row = at;
        return;
    }
}

void input(const Overlay::Input& in) {
    switch (in.kind) {
        case Overlay::Input::KEY:
            if (in.x == Overlay::UP) move(-1);
            else if (in.x == Overlay::DOWN) move(1);
            else if (in.x == Overlay::ENTER) choose();
            else if (in.x == Overlay::BACK) back();
            else if (in.x == Overlay::ERASE) erase();
            else {
                const Row row = rows()[s_row];
                if (row.steps && row.usable) step(in.x == Overlay::LEFT ? -1 : 1);
                else if (row.opens && row.usable && in.x == Overlay::RIGHT) follow(row);
            }
            return;
        case Overlay::Input::TEXT:
            type((char)in.x);
            return;
        case Overlay::Input::WHEEL:
            if (in.y != 0) move(in.y > 0 ? -1 : 1);
            return;
        default:
            break;
    }
    if (s_rowHeight == 0 || in.x < s_left || in.x >= s_right || in.y < s_top) return;
    const std::vector<Row> r = rows();
    const int at = (in.y - s_top) / s_rowHeight;
    if (at >= (int)r.size() || !r[at].usable) return;
    s_row = at;
    if (in.kind == Overlay::Input::MOVE) return;
    if (r[at].steps) step(in.kind == Overlay::Input::RIGHT_CLICK || (in.x >= s_valueX && in.x < s_valueX + s_rowHeight) ? -1 : 1);
    else if (r[at].opens && (in.kind == Overlay::Input::RIGHT_CLICK || in.x >= s_right - 2 * s_rowHeight)) follow(r[at]);
    else if (in.kind == Overlay::Input::CLICK && !field(r[at].action)) choose();
}

// ---- drawing ----

const uint32_t PANEL = 0xF0181C24, LINE = 0xFFFFA81A, TEXT = 0xFFEDF0F5, VALUE = 0xFF8CCCFF, DARK = 0xFF0F0F14, GREY = 0xFF7D828F;
const char* const FONT = "SansSerif";

void fill(Overlay::Picture& p, int x, int y, int width, int height, uint32_t colour) {
    for (int j = std::max(y, 0); j < std::min(y + height, p.height); j++)
        for (int i = std::max(x, 0); i < std::min(x + width, p.width); i++) p.pixels[(size_t)j * p.width + i] = colour;
}

void write(Overlay::Picture& p, const std::string& s, int style, int size, int x, int y, uint32_t colour) {
    std::vector<uint8_t> mask;
    int width, height, baseline;
    if (s.empty() || !platform::renderText(FONT, style, size, s, mask, width, height, baseline)) return;
    for (int j = 0; j < height; j++) {
        for (int i = 0; i < width; i++) {
            if (mask[(size_t)j * width + i] >= 128 && x + i >= 0 && x + i < p.width && y + j >= 0 && y + j < p.height)
                p.pixels[(size_t)(y + j) * p.width + x + i] = colour;
        }
    }
}

// A hint's keys by the controller's names for them.
std::string forPad(std::string hint) {
    const std::string names[][2] = {{"Enter:", std::string(Gamepad::nameOf(Gamepad::A)) + ":"}, {"Esc:", std::string(Gamepad::nameOf(Gamepad::B)) + ":"}, {"F10:", "Menu:"}};
    for (const auto& name : names) {
        const std::string::size_type at = hint.find(name[0]);
        if (at != std::string::npos) hint.replace(at, name[0].size(), name[1]);
    }
    return hint;
}

} // namespace

void PortMenu::draw() {
    const std::vector<Row> r = rows();
    const Size window = windowSize();
    const std::string title = s_page == SETTINGS ? "Port settings" : s_page == WINDOW_SIZE ? "Window size" : s_page == SERVERS ? "Server" : s_page == GAMEPAD_PAGE ? "Gamepad" : s_page == BUTTONS_PAGE ? "Gamepad buttons"
                              : s_server == ServerList::DEFAULT ? "Add a server" : "Change a server";
    std::string state = title + text(window) + "/" + std::to_string(s_row) + (platform::Gamepad::inUse() ? "pad" : "");
    for (const Row& row : r) state += "/" + row.label + "=" + row.value + (row.usable ? "" : "!");
    if (state == s_drawn) return;
    s_drawn = state;

    // everything in units of the text's size, which follows the window's
    const int size = std::max(13, std::min(window.height / 45, window.width / 50));
    const int pad = size, rowHeight = size * 2, head = size * 3, foot = size * 5 / 2;
    Overlay::Picture p;
    p.width = std::min(size * 34, window.width);
    p.height = std::min(head + rowHeight * (int)r.size() + foot, window.height);
    p.x = (window.width - p.width) / 2;
    p.y = (window.height - p.height) / 2;
    p.pixels.assign((size_t)p.width * p.height, PANEL);
    const int valueX = p.width * 53 / 100;
    s_left = p.x;
    s_right = p.x + p.width;
    s_valueX = p.x + valueX;
    s_top = p.y + head;
    s_rowHeight = rowHeight;

    fill(p, 0, 0, p.width, std::max(2, size / 6), LINE);
    write(p, title, 1, size * 4 / 3, pad, size * 3 / 4, LINE);
    for (size_t i = 0; i < r.size(); i++) {
        const Row& row = r[i];
        const bool picked = (int)i == s_row;
        const int y = head + (int)i * rowHeight, textY = y + (rowHeight - size) / 2 - size / 8;
        if (picked) fill(p, pad / 2, y, p.width - pad, rowHeight - 2, LINE);
        write(p, row.label, 0, size, pad, textY, picked ? DARK : row.usable ? TEXT : GREY);
        const uint32_t colour = picked ? DARK : row.usable ? VALUE : GREY;
        const bool typing = picked && field(row.action);
        write(p, field(row.action) ? cut(row.value, VALUE_TEXT, true) + (typing ? "_" : "") : row.value, 0, size, valueX + rowHeight, textY, colour);
        if (picked && row.steps) write(p, "<", 1, size, valueX + size / 2, textY, colour);
        if ((picked && row.steps) || row.opens) write(p, ">", 1, size, p.width - pad - size, textY, colour);
    }
    std::string hint = r[s_row].hint.empty() ? "Esc: back    F10: close" : r[s_row].hint;
    if (platform::Gamepad::inUse()) hint = forPad(hint);
    write(p, hint, 0, std::max(11, size * 4 / 5), pad, p.height - foot + size * 3 / 4, GREY);
    Overlay::show(p);
}

void PortMenu::frame() {
    if (GameShell::frame == nullptr) return;
    const bool isOpen = Overlay::isOpen();
    if (isOpen && !s_wasOpen) {
        open(SETTINGS);
        while (!rows()[s_row].usable) s_row++;  // Close always is
        s_drawn.clear();
        s_rowHeight = 0;
    }
    s_wasOpen = isOpen;
    if (!isOpen) return;
    Overlay::Input in;
    while (Overlay::isOpen() && Overlay::next(in)) input(in);
    if (!Overlay::isOpen()) return;
    // the mode can change under the menu (full screen losing focus)
    if (s_page == WINDOW_SIZE && fullScreen()) open(SETTINGS);
    s_row = std::min(s_row, (int)rows().size() - 1);
    draw();
}

void PortMenu::applySaved() {
    TextureDetail::apply();
    platform::Scaling::enable(Preferences::sdScaling);
    if (Preferences::tweening != 0) SeqType::setTweening(Preferences::tweening);
    if (Preferences::frameLimit != 0) GameShell::instance->configureTargetFPS();
    if (Preferences::windowWidth == 0 || GameShell::frame == nullptr) return;
    int width = 0, height = 0;
    platform::displayArea(width, height);
    if (Preferences::windowWidth <= width && Preferences::windowHeight <= height)
        GameShell::frame->setSize(Preferences::windowWidth, Preferences::windowHeight);
}

} // namespace rt4
