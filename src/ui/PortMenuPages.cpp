#include "ui/PortMenuPages.h"

#include "client/Client.h"
#include <algorithm>
#include <cctype>

#include "audio/MidiPlayer.h"
#include "client/GameShell.h"
#include "config/ConsoleProfile.h"
#include "config/Preferences.h"
#include "config/SeqType.h"
#include "core/MonotonicClock.h"
#include "gamepad/PadSettings.h"
#include "gamepad/PadSky.h"
#include "graphics/GlRenderer.h"
#include "graphics/Rasteriser.h"
#include "graphics/TextureDetail.h"
#include "net/CreateManager.h"
#include "net/LoginManager.h"
#include "net/ServerList.h"
#include "platform/Gamepad.h"
#include "platform/MidiOutput.h"
#include "platform/Overlay.h"
#include "platform/Platform.h"
#include "platform/Scaling.h"
#include "platform/Smaa.h"
#include "ui/CameraKeys.h"
#include "ui/ConsoleMenus.h"
#include "ui/DisplayMode.h"
#include "ui/GraphicsSettings.h"
#include "ui/PortMenu.h"
#include "ui/SmaaMenu.h"
#include "ui/TitleScreen.h"
#include "world/SceneGraph.h"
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

void leadsTo(Client& client, Row& row, Pages::Page page) {
    row.follow = [page, &client] { client.portMenuPages.open(page); };
}

void addBack(Client& client, Rows& rows, const std::string& label, const std::string& hint = "") {
    if (ConsoleProfile::isOn()) rows.erase(std::remove_if(rows.begin(), rows.end(), [](const Row& row) { return !row.isOfMode; }), rows.end());
    rows.push_back(Row(label, "", hint));
    rows.back().choose = [&client] { client.portMenuPages.back(); };
}

// ---- The settings ------------------------------------------------------------------------------

Row smaaRow(Client& client) {
    std::string preset = platform::Smaa::name(platform::Smaa::preset());
    preset[0] = (char)std::toupper((unsigned char)preset[0]);
    Row row("SMAA anti-aliasing", !client.gl.enabled ? "High Detail only" : client.smaaMenu.supported() ? preset : "Not supported", "Smooths the edges of the 3D view");
    row.isUsable = client.smaaMenu.supported();
    row.isOfMode = client.gl.enabled;
    row.change = [&client](int by) { client.smaaMenu.set((platform::Smaa::Preset)step(platform::Smaa::preset(), by, platform::Smaa::ULTRA + 1)); };
    return row;
}

Row textureRow(Client& client) {
    const int detail = client.preferences.textureDetail;  // 1, 2 or 4
    std::string value = "High Detail only";
    if (client.gl.enabled) {
        value = detail == 1 ? "Original" : std::to_string(detail) + "x (FSR)";
        if (detail != 1 && client.textureDetail.percentage() < 100) value += " - " + percent(client.textureDetail.percentage());
    }
    Row row("Texture detail", value, "Sharper textures up close, kept on disk once made");
    row.isUsable = row.isOfMode = client.gl.enabled;
    row.change = [detail, &client](int by) {
        client.preferences.textureDetail = 1 << step(detail / 2, by, 3);
        client.textureDetail.apply();
        client.preferences.write();
    };
    return row;
}

Row scalingRow(Client& client) {
    Row row("SD picture", client.gl.enabled ? "Standard Detail only" : client.preferences.sdScaling ? "Fits the window" : "Original size", "Fits the window: enlarged with sharp-bilinear");
    row.isUsable = !client.gl.enabled;
    row.isOfMode = !ConsoleProfile::isOn();
    row.change = [&client](int) {
        client.preferences.sdScaling = !client.preferences.sdScaling;
        platform::Scaling::enable(client.preferences.sdScaling);
        client.preferences.write();
    };
    return row;
}

Row hudRow(Client& client) {
    static const int SCALES[] = {100, 110, 125, 150, 175, 200, 225, 250, 300, 350, 400};
    const double most = GameShell::hudScaleLimit(client.frameWidth, client.frameHeight) * 100.0;
    std::vector<int> scales;  // that the window has room for
    for (int scale : SCALES) if (scale == 100 || scale <= most) scales.push_back(scale);

    const bool isSd = client.displayMode.isSdResizable(), isResizable = (client.gl.enabled || isSd) && client.displayMode.getWindowMode() >= 2, hasRoom = scales.size() > 1;
    Row row("HUD scale", !isResizable ? "Resizable only" : !hasRoom ? "Needs a larger window" : percent(std::min(client.preferences.hudScale, (int)most)),
            isSd ? "Larger interfaces and text, and a coarser scene, which is faster" : "Larger interfaces and text; the scene keeps its detail");
    row.isUsable = isResizable && hasRoom;
    row.isOfMode = !ConsoleProfile::isOn();
    row.change = [scales, &client](int by) {
        int at = placeOf(scales, client.preferences.hudScale);
        // from a saved scale the window has no room for, left leads to the largest it has
        if (client.preferences.hudScale > scales.back() && by < 0) at++;
        client.preferences.hudScale = scales[step(at, by, (int)scales.size())];
        client.updateCanvasSize();
        client.displayMode.canvasReplaceTime = MonotonicClock::currentTimeMillis() + 500;  // as for a new window size
        client.preferences.write();
    };
    return row;
}

Row animationRow(Client& client) {
    const int tweening = client.seqTypes.tweening();  // which ::tween changes too
    Row row("Animation smoothing", tweening == SeqType::ALL ? "All" : tweening == SeqType::GAME ? "Game's own" : "Off",
            tweening == SeqType::ALL ? "Every animation is blended between its frames"
            : tweening == SeqType::GAME ? "Only the animations the game marks for it" : "Animations step from frame to frame");
    row.change = [tweening, &client](int by) {
        client.preferences.tweening = step(tweening, by, 3);
        client.seqTypes.setTweening(client.preferences.tweening);
        client.preferences.write();
    };
    return row;
}

Row motionRow(Client& client) {
    Row row("Smooth movement", client.preferences.smoothMotion ? "On" : "Off",
            client.preferences.smoothMotion ? "People and the camera move in every frame" : "They move 50 times a second, as in the original");
    row.change = [&client](int) {
        client.preferences.smoothMotion = !client.preferences.smoothMotion;
        client.preferences.write();
    };
    return row;
}

Row distanceRow(Client& client) {
    static const char* const NAMES[] = {"Tiny", "Near", "Reduced", "Normal"};  // Preferences::RenderDistance
    const int distance = client.preferences.renderDistance;
    Row row("Render distance", NAMES[distance], "How far the 3D view reaches: less is faster");
    row.change = [distance, &client](int by) {
        client.preferences.renderDistance = step(distance, by, Preferences::DRAW_NORMAL + 1);
        client.scene.visibility = client.gl.enabled ? client.preferences.viewTiles() : client.preferences.sdViewTiles();
        client.preferences.write();
    };
    return row;
}

Row frameLimitRow(Client& client) {
    static const std::vector<int> limits = {0, 30, 60, 75, 100, 120, 144, 165, 240, PortMenu::UNLIMITED};  // 0: the display's rate
    const int limit = client.preferences.frameLimit;
    Row row("Frame rate limit", limit == 0 ? "Display (" + std::to_string(GameShell::displayFps()) + ")" : limit == PortMenu::UNLIMITED ? "Unlimited" : std::to_string(limit),
            "The most frames drawn each second");
    row.change = [limit, &client](int by) {
        client.preferences.frameLimit = limits[(size_t)step(placeOf(limits, limit), by, (int)limits.size())];
        client.configureTargetFPS();
        client.preferences.write();
    };
    return row;
}

// A console's instead: fewer frames leave time for a farther view, which can still be changed on its own
Row frameTargetRow(Client& client) {
    const bool isSlow = client.preferences.frameLimit == ConsoleProfile::SLOW;
    Row row("Frame target", isSlow ? "20" : "30", isSlow ? "20 frames a second, and a farther view" : "30 frames a second, and a nearer view");
    row.change = [isSlow, &client](int) {
        ConsoleProfile::setFrameTarget(client.preferences, isSlow ? ConsoleProfile::FAST : ConsoleProfile::SLOW);
        client.scene.visibility = client.gl.enabled ? client.preferences.viewTiles() : client.preferences.sdViewTiles();
        client.configureTargetFPS();
        client.preferences.write();
    };
    return row;
}

Row midiRow(Client& client) {
    // Asked for at most once a second: the rows are made for every picture
    static std::vector<std::string> devices;
    static int64_t askedAt = -1000;
    const int64_t now = MonotonicClock::currentTimeMillis();
    if (now - askedAt >= 1000) {
        devices = platform::MidiOutput::devices();
        askedAt = now;
    }
    const std::string& chosen = client.midiPlayer.device();
    const bool isMissing = !chosen.empty() && !client.midiPlayer.deviceWorks();
    Row row("Music played by", chosen.empty() ? devices.empty() ? "Game (no MIDI devices)" : "Game's instruments" : shortened(chosen, MAX_VALUE),
            isMissing ? "Can't be opened: the game's instruments play" : chosen.empty() ? "Or by a MIDI device of this computer" : "A MIDI device; its instruments sound different");
    row.isUsable = !chosen.empty() || !devices.empty();
    row.change = [&client](int by) {
        const auto at = std::find(devices.begin(), devices.end(), client.midiPlayer.device());
        const int next = step(at == devices.end() ? 0 : (int)(at - devices.begin()) + 1, by, (int)devices.size() + 1);  // 0: the game
        client.midiPlayer.chooseDevice(next == 0 ? "" : devices[next - 1]);
    };
    return row;
}

Row cameraKeysRow(Client& client) {
    const bool letters = client.cameraKeys.hasLetters();
    Row row("Camera keys", letters ? "WASD and arrows" : "Arrows", letters ? "Click the chat line to type a message" : "Or W, A, S and D as well");
    row.change = [letters, &client](int) { client.cameraKeys.useLetters(!letters); };
    return row;
}

// ---- The game's own Graphics Options -----------------------------------------------------------

// Changing the mode, or what the map is made with, is only for while one is shown: not while it loads.
bool isShown(Client& client) { return client.state == Client::PLAYING || client.state == Client::TITLE; }

Row gameRow(Client& client, const std::string& label, bool isHdOnly, const std::string& value, const std::string& hint, const std::function<void(int)>& change) {
    Row row(label, isHdOnly && !client.gl.enabled ? "High Detail only" : value, hint);
    row.isOfMode = client.gl.enabled || !isHdOnly;
    row.isUsable = isShown(client) && row.isOfMode;
    row.change = change;
    return row;
}

// Something that is only looked at while drawing
Row flagRow(Client& client, const std::string& label, bool isHdOnly, bool& flag, const char* on, const char* off, const std::string& hint) {
    return gameRow(client, label, isHdOnly, flag ? on : off, hint, [&flag, &client](int) {
        flag = !flag;
        GraphicsSettings::save(client);
    });
}

Row brightnessRow(Client& client) {
    const int brightness = client.preferences.brightness;
    return gameRow(client, "Brightness", false, std::to_string(brightness) + " of 4", "", [brightness, &client](int by) {
        GraphicsSettings::setBrightness(client, std::max(1, std::min(4, brightness + by)));
    });
}

Row multisamplingRow(Client& client) {
    static const char* const NAMES[] = {"None", "2x", "4x"};
    const int mode = client.preferences.nextAntiAliasingMode;
    const bool isSupported = client.gl.arbMultisampleSupported;
    Row row = gameRow(client, "Anti-aliasing", true, isSupported ? NAMES[mode] : "Not supported", "The game's own, by multisampling", [mode, &client](int by) {
        client.preferences.antiAliasingMode = client.preferences.nextAntiAliasingMode = step(mode, by, 3);
        client.replaceCanvas = true;  // it comes with a new one
        client.preferences.write();
    });
    row.isUsable = row.isUsable && isSupported;
    return row;
}

Row distanceFogRow(Client& client) {
    Row row("Distance fog", client.gl.enabled ? onOff(client.preferences.distanceFog) : "High Detail only",
            client.preferences.distanceFog ? "Hides where the 3D view ends" : "No fog: where the 3D view ends can be seen");
    row.isUsable = row.isOfMode = client.gl.enabled;
    row.change = [&client](int) {
        client.preferences.distanceFog = !client.preferences.distanceFog;
        client.preferences.write();
    };
    return row;
}

Row areaFogRow(Client& client) {
    const bool isOn = client.preferences.fogEnabled;
    Row row = gameRow(client, "Area fog", true, client.preferences.distanceFog ? onOff(isOn) : "Distance fog is off", "The game's Fog option: thicker in some places",
                      [isOn, &client](int) { GraphicsSettings::setFog(client, !isOn); });
    row.isUsable = row.isUsable && client.preferences.distanceFog;
    return row;
}

Rows graphicsRows(Client& client) {
    static const char* const SHADOWS[] = {"Off", "Static", "Dynamic"};
    const Preferences& now = client.preferences;
    const bool lighting = now.highDetailLighting, water = now.highWaterDetail, textures = now.highDetailTextures;
    const int shadows = now.sceneryShadowsType;
    Rows rows = {distanceRow(client), distanceFogRow(client), areaFogRow(client), smaaRow(client), multisamplingRow(client), textureRow(client),
        gameRow(client, "Texture quality", false, textures ? "High" : "Low", "The game's Texture detail option", [textures, &client](int) { GraphicsSettings::setHighDetailTextures(client, !textures); }),
        gameRow(client, "Lighting detail", true, lighting ? "High" : "Low", "Loads the map again", [lighting, &client](int) { GraphicsSettings::setHighDetailLighting(client, !lighting); }),
        gameRow(client, "Water detail", true, water ? "High" : "Low", "Loads the map again", [water, &client](int) { GraphicsSettings::setHighWaterDetail(client, !water); }),
        gameRow(client, "Scenery shadows", true, SHADOWS[shadows], "Dynamic: those of moving scenery move, too", [shadows, &client](int by) { GraphicsSettings::setSceneryShadows(client, step(shadows, by, 3)); }),
        flagRow(client, "Character shadows", false, client.preferences.characterShadowsOn, "On", "Off", "Of people and animals"),
        flagRow(client, "Flickering effects", true, client.preferences.flickeringEffectsOn, "On", "Off", "Of fires and other lights"),
    };
    addBack(client, rows, "Back");
    return rows;
}

Rows sceneRows(Client& client) {
    const Preferences& now = client.preferences;
    const bool levels = now.allLevelsVisible, roofs = now.removeRoofsSelectively, decorations = now.showGroundDecorations, isHd = client.gl.enabled;
    Rows rows = {
        gameRow(client, "Visible levels", false, isHd ? "Always all" : levels ? "All" : "Current", "Loads the map again", [levels, &client](int) { GraphicsSettings::setAllLevelsVisible(client, !levels); }),
        gameRow(client, "Remove roofs", false, !isHd && !levels ? "Needs all levels" : roofs ? "Selectively" : "Always", "Selectively: only those over you", [roofs, &client](int) { GraphicsSettings::setRemoveRoofsSelectively(client, !roofs); }),
        gameRow(client, "Ground decoration", false, onOff(decorations), "Grass, flowers and stones. Loads the map again", [decorations, &client](int) { GraphicsSettings::setGroundDecorations(client, !decorations); }),
        flagRow(client, "Ground textures", false, client.preferences.manyGroundTextures, "Many", "Few", "Few: the ground in plain colors"),
        flagRow(client, "Idle animations", false, client.preferences.manyIdleAnimations, "Many", "Few", "An option of the game that changes nothing"),
        animationRow(client), motionRow(client)};
    rows[0].isUsable = rows[0].isUsable && !isHd;
    rows[0].isOfMode = rows[3].isOfMode = !isHd;
    rows[1].isUsable = rows[1].isUsable && (isHd || levels);
    if (isHd) rows[3].value = "Always many";
    rows[3].isUsable = rows[3].isUsable && !isHd;
    addBack(client, rows, "Back");
    return rows;
}

Row edgesRow() {
    Row row("Smooth edges", ConsoleProfile::hasSmoothEdges() ? "On" : "Off", "In the world. On the PlayStation 2 itself only");
    row.change = [](int) {
        ConsoleProfile::setSmoothEdges(!ConsoleProfile::hasSmoothEdges());
        ConsoleProfile::save();
    };
    return row;
}

// Only in the PlayStation 2's profile
Row mapRow() {
    Row row("Minimap", ConsoleProfile::hasMapAlways() ? "Always" : "While held", std::string("While held: only as long as ") + platform::Gamepad::nameOf(platform::Gamepad::RS) + " is held, for more view and speed");
    row.change = [](int) {
        ConsoleProfile::setMapAlways(!ConsoleProfile::hasMapAlways());
        ConsoleProfile::save();
    };
    return row;
}

Row loginRow(Client& client) {
    Row row("Login screen", ConsoleProfile::wantsLoginScene() ? "World" : "Picture", "World: a flight over it. Picture: the title with flames, which is there sooner");
    row.change = [&client](int) {
        ConsoleProfile::setLoginScene(!ConsoleProfile::wantsLoginScene());
        ConsoleProfile::save();
        if (client.state == Client::TITLE && client.login.step == 0 && client.accountCreation.step == 0) client.titleScreen.open();
    };
    return row;
}

// Only in the console profile
Row widescreenRow(Client& client) {
    Row row("Widescreen", ConsoleProfile::isWide() ? "On" : "Off", "Anamorphic: the same pixels, for a 16:9 television");
    row.change = [&client](int) {
        ConsoleProfile::setWide(!ConsoleProfile::isWide());
        ConsoleProfile::save();
        client.useConsolePicture();
        client.updateCanvasSize();
        client.displayMode.canvasReplaceTime = MonotonicClock::currentTimeMillis() + 500;  // as for a new window size
    };
    row.isUsable = ConsoleProfile::canBeWide();
    return row;
}

// ---- The first page, and the display's ---------------------------------------------------------

// The display modes as the menu shows them. Each is one of DisplayMode's, but for the second, which the game doesn't know.
const struct {
    const char* name;
    DisplayMode::Mode mode;
    bool isSdResizable;
} MODES[] = {
    {"Standard detail", DisplayMode::SD, false},
    {"Standard detail, resizable", DisplayMode::SD, true},
    {"High detail, small", DisplayMode::HD_FIXED, false},
    {"High detail, resizable", DisplayMode::HD_RESIZABLE, false},
    {"Full screen", DisplayMode::FULL_SCREEN, false},
};

int modeNow(Client& client) {  // its place in MODES
    const bool isSdResizable = client.displayMode.isSdResizable();
    const int mode = client.displayMode.rendererMode();
    for (int i = 0; i < (int)(sizeof MODES / sizeof *MODES); i++) if (MODES[i].mode == mode && MODES[i].isSdResizable == isSdResizable) return i;
    return 0;
}

Rows displayRows(Client& client) {
    Rows rows = {Row("Display mode", MODES[modeNow(client)].name, "Enter: standard or high detail, full screen")};
    leadsTo(client, rows.back(), Pages::DISPLAY_MODE);
    rows.push_back(Row("Window size", client.portMenuPages.isFullScreen() ? "Full screen" : nameOf(client.portMenuPages.windowSize()), "Enter: choose a size"));
    rows.back().isUsable = !client.portMenuPages.isFullScreen();
    leadsTo(client, rows.back(), Pages::WINDOW_SIZE);
    if (ConsoleProfile::isOn()) {
        rows[0].isOfMode = rows[1].isOfMode = false;
        rows.push_back(widescreenRow(client));
        if (ConsoleProfile::hasLargeView()) {
            rows.push_back(mapRow());
            rows.push_back(edgesRow());
            rows.push_back(loginRow(client));
        }
    }
    for (const Row& row : {brightnessRow(client), scalingRow(client), hudRow(client), ConsoleProfile::isOn() ? frameTargetRow(client) : frameLimitRow(client)}) rows.push_back(row);
    addBack(client, rows, "Back");
    return rows;
}

Rows settingsRows(Client& client) {
    Rows rows = {Row("Display", ConsoleProfile::isOn() ? "" : MODES[modeNow(client)].name, ConsoleProfile::isOn() ? "Widescreen, brightness, frame target" : "Mode, window, brightness, HUD scale, frame rate"),
                 Row("Graphics", "", ConsoleProfile::isSd() ? "Distance, textures, shadows" : "Distance, fog, anti-aliasing, textures, light, shadows"),
                 Row("Scene", "", "Levels, roofs, the ground, animations")};
    leadsTo(client, rows[0], Pages::DISPLAY);
    leadsTo(client, rows[1], Pages::GRAPHICS);
    leadsTo(client, rows[2], Pages::SCENE);
    if (!ConsoleProfile::isOn()) {  // the devices and the keyboard are a computer's
        rows.push_back(midiRow(client));
        rows.push_back(cameraKeysRow(client));
    }

    const int server = client.servers.chosen();
    const std::string name = server == ServerList::DEFAULT ? "Default" : client.servers.servers()[(size_t)server].name;
    rows.push_back(Row("Server", client.servers.restartNeeded() ? "After a restart" : shortened(name, MAX_VALUE), "Enter: choose or add a server"));
    leadsTo(client, rows.back(), Pages::SERVERS);

    rows.push_back(Row("Gamepad", Gamepad::connected() ? "Connected" : "Not connected", "Enter: sticks, camera, buttons"));
    leadsTo(client, rows.back(), Pages::GAMEPAD);

    if (ConsoleProfile::isOn() && client.state == Client::PLAYING) {
        rows.push_back(Row("Log out", "", "Back to the title screen"));
        rows.back().choose = [&client]() {
            platform::Overlay::close();
            ConsoleMenus::logOut(client);
        };
    }

    addBack(client, rows, "Close");
    return rows;
}

// ---- The window's sizes ------------------------------------------------------------------------

Rows sizeRows(Client& client) {
    static const Pages::Size SIZES[] = {{765, 503}, {1024, 768}, {1280, 720}, {1280, 960}, {1366, 768}, {1600, 900}, {1920, 1080}, {2560, 1440}, {3440, 1440}, {3840, 2160}};
    const Pages::Size now = client.portMenuPages.windowSize();
    int width = 0, height = 0;
    platform::displayArea(width, height);
    Rows rows;
    for (const Pages::Size& size : SIZES) {
        if (size.width > width || size.height > height) continue;
        rows.push_back(Row(nameOf(size), size.width == now.width && size.height == now.height ? "Current" : "", "Enter: use this size"));
        rows.back().choose = [size, &client] {
            client.preferences.windowWidth = size.width;
            client.preferences.windowHeight = size.height;
            client.mainWindow->setSize(size.width, size.height);
            client.preferences.write();
        };
    }
    addBack(client, rows, "Back");
    return rows;
}

// ---- The servers -------------------------------------------------------------------------------

} // namespace

struct PortMenuPages::Hidden {
    int leftAt[Pages::PAGES] = {};  // the row that led on to another page, for each page
    int fullScreenMode = -1;  // which of DisplayMode::fullScreenModes; -1 until it is asked for
    int edited = ServerList::DEFAULT;  // which server; DEFAULT for a new one
    Pages::Field name = {"", 40, [](char) { return true; }};
    Pages::Field address = {"", 260, [](char c) { return c != ' '; }};
    Pages::Field port = {"", 5, [](char c) { return c >= '0' && c <= '9'; }};
};

namespace {

typedef PortMenuPages::Hidden Hidden;

// ---- The display's modes -----------------------------------------------------------------------

Rows modeRows(Client& client, PortMenuPages::Hidden& my) {
    const std::vector<platform::DisplayModeInfo>& sizes = client.displayMode.fullScreenModes();
    if (my.fullScreenMode == -1 && !sizes.empty()) {  // the last one used, or the largest
        my.fullScreenMode = (int)sizes.size() - 1;
        for (size_t i = 0; i < sizes.size(); i++)
            if (sizes[i].width == client.preferences.fullScreenWidth && sizes[i].height == client.preferences.fullScreenHeight) my.fullScreenMode = (int)i;
    }
    const int mode = modeNow(client);
    Rows rows;
    for (int i = 0; i < (int)(sizeof MODES / sizeof *MODES); i++) {
        const bool isFull = MODES[i].mode == DisplayMode::FULL_SCREEN;
        rows.push_back(Row(MODES[i].name, i == mode ? "Current" : "", isFull ? "Enter: the whole display, in the size below" : "Enter: use this mode, now and at the next start"));
        rows.back().isUsable = isShown(client) && (!isFull || !sizes.empty());
        rows.back().choose = [i, isFull, &sizes, &my, &client] {
            const bool isLogin = client.state == Client::TITLE;
            if (!isFull) client.displayMode.chooseSdResizable(MODES[i].isSdResizable);  // full screen leads back to what was before it
            client.displayMode.setWindowMode(false, MODES[i].mode, isFull ? sizes[my.fullScreenMode].width : -1, isFull ? sizes[my.fullScreenMode].height : -1);
            if (isLogin) client.titleScreen.open();  // its scripts show what belongs to the mode
            if (isFull) return;
            client.preferences.windowMode = client.displayMode.rendererMode();  // it may have to be another
            client.preferences.write();
        };
    }
    rows.push_back(Row("Full screen size", sizes.empty() ? "None" : nameOf(Pages::Size{sizes[my.fullScreenMode].width, sizes[my.fullScreenMode].height}), "Then choose Full screen"));
    rows.back().isUsable = !sizes.empty();
    rows.back().change = [&sizes, &my](int by) { my.fullScreenMode = step(my.fullScreenMode, by, (int)sizes.size()); };
    addBack(client, rows, "Back");
    return rows;
}

void editServer(Client& client, Hidden& my, int server) {
    my.edited = server;
    const bool isNew = server == ServerList::DEFAULT;
    my.name.text = isNew ? "" : client.servers.servers()[(size_t)server].name;
    my.address.text = isNew ? "" : client.servers.servers()[(size_t)server].address;
    my.port.text = isNew ? "43595" : std::to_string(client.servers.servers()[(size_t)server].port);
    client.portMenuPages.open(Pages::EDIT_SERVER);
}

Row serverRow(Client& client, int server, const std::string& name, const ServerList::Server& address, const std::string& hint) {
    Row row((server == client.servers.chosen() ? "* " : "") + name, shortened(address.toString(), MAX_VALUE), hint);
    row.choose = [server, &client] {
        client.servers.choose(server);
        if (client.servers.restartNeeded()) client.portMenuPages.row = (int)client.portMenuPages.rows().size() - 2;  // the row that does it
    };
    return row;
}

Rows serverRows(Client& client, Hidden& my) {
    Rows rows = {serverRow(client, ServerList::DEFAULT, "Default", client.servers.defaultServer(), "Enter: use it. From config.json, or built in")};
    const std::vector<ServerList::Server>& servers = client.servers.servers();
    for (int i = 0; i < (int)servers.size(); i++) {
        rows.push_back(serverRow(client, i, shortened(servers[i].name, MAX_LABEL - 2), servers[i], "Enter: use it    Right: change or remove it"));
        rows.back().follow = [i, &my, &client] { editServer(client, my, i); };
    }
    rows.push_back(Row("Add a server", "", "Its address and port"));
    rows.back().follow = [&my, &client] { editServer(client, my, ServerList::DEFAULT); };
    if (client.servers.restartNeeded()) {
        rows.push_back(Row("Restart now to switch", "", "Closes the game and starts it on the server chosen"));
        rows.back().choose = [&client] {
            platform::restartOnExit();
            platform::Overlay::close();
            client.leave();
        };
    }
    addBack(client, rows, "Back", "* is the server in use");
    return rows;
}

Row fieldRow(Client& client, const std::string& label, Pages::Field& field, const std::string& hint) {
    Row row(label, field.text, hint);
    row.field = &field;
    row.choose = [&client] { client.portMenuPages.row = client.portMenuPages.rows()[client.portMenuPages.row + 1].isUsable ? client.portMenuPages.row + 1 : 0; };  // on to the next
    return row;
}

Rows editRows(Client& client, Hidden& my) {
    ServerList::Server server;
    const bool isGood = ServerList::parse(my.name.text, my.address.text, my.port.text, server);
    Rows rows = {fieldRow(client, "Name", my.name, "Type a name, or leave it empty"), fieldRow(client, "Address", my.address, "Type or paste (Ctrl+V) an IP address or a host name"),
                 fieldRow(client, "Port", my.port, "43594 + the server's world: 43595 for world 1")};
    rows.push_back(Row("Save", isGood ? "" : my.address.text.empty() ? "Needs an address" : "Check address and port", "Keeps it in the list"));
    rows.back().isUsable = isGood;
    rows.back().choose = [server, &my, &client] {
        const int place = my.edited == ServerList::DEFAULT ? (int)client.servers.servers().size() : my.edited;
        client.servers.put(my.edited, server);
        client.portMenuPages.open(Pages::SERVERS);
        client.portMenuPages.row = place + 1;
    };
    if (my.edited != ServerList::DEFAULT) {
        rows.push_back(Row("Remove", "", "Takes it off the list"));
        rows.back().choose = [&my, &client] {
            client.servers.remove(my.edited);
            client.portMenuPages.open(Pages::SERVERS);
        };
    }
    addBack(client, rows, "Cancel");
    return rows;
}

// ---- The gamepad -------------------------------------------------------------------------------

// A row that changes something of the controller's settings, which are then saved
Row padRow(Client& client, const std::string& label, const std::string& value, const std::string& hint, const std::function<void(PadSettings::Values&, int)>& change) {
    Row row(label, value, hint);
    row.change = [change, &client](int by) {
        change(client.padSettings.now(), by);
        client.padSettings.save();
    };
    return row;
}

// Something the port does by itself. isFor: with the way the left stick is set now
Row automaticRow(Client& client, const std::string& label, bool isOn, bool isFor, const std::string& otherwise, const std::string& hint, const std::function<void(PadSettings::Values&, int)>& change) {
    const bool isPublic = client.servers.isPublic();
    Row row = padRow(client, label, isPublic ? "Off on this server" : isFor ? onOff(isOn) : otherwise, isPublic ? "For 2009scape's public servers, or one not known yet" : hint, change);
    row.isUsable = isFor && !isPublic;
    return row;
}

Row cursorSnapRow(Client& client) {
    const PadSettings::Values& now = client.padSettings.now();
    Row row = padRow(client, "Cursor snap", now.sky ? onOff(now.snap) : "Sky cursor only", now.snap ? "It slows down over things and settles on them" : "It moves freely and stays where you leave it",
                     [](PadSettings::Values& v, int) { v.snap = !v.snap; });
    row.isUsable = now.sky;
    return row;
}

Rows padRows(Client& client) {
    typedef PadSettings::Values Values;
    const Values& now = client.padSettings.now();
    Rows rows = {
        padRow(client, "Left stick", now.sky ? "Sky cursor" : "Walks", now.sky ? "Moves a marker over the ground, to act from there" : "Walks the way it is pushed", [&client](Values&, int) { client.padSky.toggle(); }),
        automaticRow(client, "Open doors", now.doors, !now.sky, "Walking only", "Walking into a closed door or gate opens it", [](Values& v, int) { v.doors = !v.doors; }),
        automaticRow(client, "Action queue", now.queue, now.sky, "Sky cursor only", "What you choose while busy waits its turn", [](Values& v, int) { v.queue = !v.queue; }),
        cursorSnapRow(client),
        padRow(client, "Camera speed", percent(now.cameraSpeed), "Of the right stick", [](Values& v, int by) { v.cameraSpeed = std::max(25, std::min(300, v.cameraSpeed + by * 25)); }),
        padRow(client, "Invert camera tilt", onOff(now.invertTilt), "On: up looks down", [](Values& v, int) { v.invertTilt = !v.invertTilt; }),
        padRow(client, "Stick dead zone", percent(now.deadZone), "Larger if something moves with the sticks let go", [](Values& v, int by) { v.deadZone = std::max(5, std::min(50, v.deadZone + by * 5)); }),
        padRow(client, "Vibration", onOff(now.vibration), "When you are hurt", [](Values& v, int) {
            v.vibration = !v.vibration;
            if (v.vibration) Gamepad::rumble(0.6f, 200);
        }),
    };
    rows.push_back(Row("Buttons", "", "Enter: choose which button does what"));
    leadsTo(client, rows.back(), Pages::BUTTONS);
    addBack(client, rows, "Back");
    return rows;
}

Rows buttonRows(Client& client) {
    static const struct { Gamepad::Button button; const char* use; } USES[] = {
        {Gamepad::A, "Use, choose"}, {Gamepad::B, "Cancel, back"}, {Gamepad::X, "More options"}, {Gamepad::Y, "Items"}, {Gamepad::LB, "Previous target"},
        {Gamepad::RB, "Next target"}, {Gamepad::LT, "Side tabs"}, {Gamepad::RT, "Run or walk"}, {Gamepad::VIEW, "World map, chat"}, {Gamepad::LS, "Walk or sky cursor"},
        {Gamepad::RS, "Look north"}};
    Rows rows;
    for (const auto& one : USES) {
        const Gamepad::Button button = one.button;
        rows.push_back(padRow(client, one.use, Gamepad::nameOf(button), "Left, right: another button, which trades places",
                              [button](PadSettings::Values& v, int by) { PadSettings::stepButton(v, button, by); }));
    }
    rows.push_back(Row("As they were", "", "Enter: every button back to its own"));
    rows.back().choose = [&client] {
        const PadSettings::Values usual;
        std::copy(usual.buttons, usual.buttons + Gamepad::BUTTONS, client.padSettings.now().buttons);
        client.padSettings.save();
    };
    addBack(client, rows, "Back");
    return rows;
}

} // namespace

PortMenuPages::PortMenuPages(Client& client) : client_(client), hidden(new Hidden()) {}
PortMenuPages::~PortMenuPages() = default;

// ---- Going from one to another -----------------------------------------------------------------

std::vector<Row> PortMenuPages::rows() {
    Hidden& my = *hidden;
    switch (page) {
    case DISPLAY: return displayRows(client_);
    case GRAPHICS: return graphicsRows(client_);
    case SCENE: return sceneRows(client_);
    case DISPLAY_MODE: return modeRows(client_, my);
    case WINDOW_SIZE: return sizeRows(client_);
    case SERVERS: return serverRows(client_, my);
    case EDIT_SERVER: return editRows(client_, my);
    case GAMEPAD: return padRows(client_);
    case BUTTONS: return buttonRows(client_);
    default: return settingsRows(client_);
    }
}

std::string PortMenuPages::title() {
    Hidden& my = *hidden;
    switch (page) {
    case DISPLAY: return "Display";
    case GRAPHICS: return "Graphics";
    case SCENE: return "Scene";
    case DISPLAY_MODE: return "Display mode";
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
    if (page == SERVERS) row = client_.servers.chosen() + 1;  // the default is first
    if (page == DISPLAY_MODE) row = modeNow(client_);
    if (page != WINDOW_SIZE) return;
    const Rows sizes = rows();
    for (size_t i = 0; i < sizes.size(); i++) if (!sizes[i].value.empty()) row = (int)i;  // the current one
}

void PortMenuPages::back() {
    Hidden& my = *hidden;
    if (page == SETTINGS) return platform::Overlay::close();
    if (page == EDIT_SERVER) return open(SERVERS);
    page = page == BUTTONS ? GAMEPAD : page == DISPLAY_MODE || page == WINDOW_SIZE ? DISPLAY : SETTINGS;
    row = my.leftAt[page];
}

bool PortMenuPages::isFullScreen() { return client_.fullScreenWindow != nullptr; }

PortMenuPages::Size PortMenuPages::windowSize() {
    const platform::Window::Size size = client_.window()->shownSize();
    return Size{size.width, size.height};
}

} // namespace rt4
