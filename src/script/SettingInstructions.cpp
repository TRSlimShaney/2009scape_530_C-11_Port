// The instructions about the client: its settings, the window, logging in and the list of worlds.
#include <algorithm>
#include <cstdlib>
#include <vector>

#include "audio/MusicPlayer.h"
#include "cache/Js5.h"
#include "client/GameShell.h"
#include "client/client.h"
#include "config/LocTypeList.h"
#include "config/NpcTypeList.h"
#include "config/ObjTypeList.h"
#include "config/Preferences.h"
#include "core/ColorUtils.h"
#include "graphics/Atmosphere.h"
#include "graphics/GlRenderer.h"
#include "graphics/Materials.h"
#include "graphics/Rasteriser.h"
#include "graphics/Model.h"
#include "graphics/Sprite.h"
#include "graphics/Textures.h"
#include "net/CreateManager.h"
#include "net/HostName.h"
#include "net/LoginManager.h"
#include "net/WebPage.h"
#include "net/WorldList.h"
#include "script/ScriptRun.h"
#include "script/ScriptRunner.h"
#include "ui/Component.h"
#include "ui/DisplayMode.h"
#include "ui/InterfaceList.h"
#include "ui/MiniMap.h"
#include "ui/MiniMenu.h"
#include "ui/SmaaMenu.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/Roofs.h"
#include "world/SceneGraph.h"

namespace rt4 {

namespace {

int clamp(int value, int least, int most) { return value < least ? least : value > most ? most : value; }

// One of three choices; the first if it's none of them.
int choice(int value) { return value < 0 || value > 2 ? 0 : value; }

template <int* NUMBER> void get(ScriptRun& s) { s.push(*NUMBER); }
template <bool* FLAG> void get(ScriptRun& s) { s.pushFlag(*FLAG); }

// ---- Settings ----------------------------------------------------------------------------------

void save() {
    Preferences::write();
    Preferences::sentToServer = false;
}

template <bool* FLAG> void set(ScriptRun& s) {
    *FLAG = s.flag();
    save();
}

// The map is made anew, for what it's made with has changed.
void remakeScene() {
    if (client::gameState == 10 && GlRenderer::enabled) client::setGameState(28);
    if (client::gameState == 30) client::setGameState(25);
}

void useBrightness() {
    static const float EXPONENTS[] = {0.9f, 0.8f, 0.7f, 0.6f};
    const int brightness = Preferences::brightness;
    if (GlRenderer::enabled && Preferences::highDetailLighting) Rasteriser::setBrightness(0.7f);
    else if (brightness >= 1 && brightness <= 4) Rasteriser::setBrightness(EXPONENTS[brightness - 1]);
}

const ScriptInstruction SETTING[] = {
    {6001, [](ScriptRun& s) {
        Preferences::brightness = clamp(s.number(), 1, 4);
        if (!GlRenderer::enabled || !Preferences::highDetailLighting) useBrightness();
        if (GlRenderer::enabled) {
            Atmosphere::finishFade();
            if (!Preferences::highDetailLighting) remakeScene();
        }
        ObjTypeList::objectSpriteCache.clear();
        save();
    }},
    {6002, [](ScriptRun& s) {
        Preferences::setAllVisibleLevels(s.flag());
        LocTypeList::clear();
        remakeScene();
        Roofs::reset();
        save();
    }},
    {6003, [](ScriptRun& s) {
        Preferences::removeRoofsSelectively = s.flag();
        Roofs::reset();
        save();
    }},
    {6005, [](ScriptRun& s) {
        Preferences::showGroundDecorations = s.flag();
        remakeScene();
        save();
    }},
    {6006, [](ScriptRun& s) {
        Preferences::highDetailTextures = s.flag();
        Rasteriser::textures->setLowDetail(!Preferences::highDetailTextures);
        save();
    }},
    {6007, set<&Preferences::manyIdleAnimations>},
    {6008, set<&Preferences::flickeringEffectsOn>},
    {6009, set<&Preferences::manyGroundTextures>},
    {6010, set<&Preferences::characterShadowsOn>},
    {6011, [](ScriptRun& s) {
        Preferences::sceneryShadowsType = choice(s.number());
        save();
    }},
    {6012, [](ScriptRun& s) {
        if (GlRenderer::enabled) Materials::clear();
        Preferences::highDetailLighting = s.flag();
        useBrightness();
        remakeScene();
        save();
    }},
    {6014, [](ScriptRun& s) {
        Preferences::highWaterDetail = s.flag();
        if (GlRenderer::enabled) remakeScene();
        save();
    }},
    {6015, [](ScriptRun& s) {
        Preferences::fogEnabled = s.flag();
        if (GlRenderer::enabled) Atmosphere::finishFade();
        save();
    }},
    {6016, [](ScriptRun& s) {
        const int mode = s.number();
        if (GlRenderer::enabled) GameShell::replaceCanvas = true;
        Preferences::antiAliasingMode = choice(mode);
    }},
    {6017, [](ScriptRun& s) {
        Preferences::stereo = s.flag();
        client::reinitAudio();
        save();
    }},
    {6018, [](ScriptRun& s) {
        Preferences::soundEffectVolume = clamp(s.number(), 0, 127);
        save();
    }},
    {6019, [](ScriptRun& s) {
        const int volume = clamp(s.number(), 0, 255);
        if (volume != Preferences::musicVolume) MusicPlayer::setVolume(volume);
        save();
    }},
    {6020, [](ScriptRun& s) {
        Preferences::ambientSoundsVolume = clamp(s.number(), 0, 127);
        save();
    }},
    {6021, [](ScriptRun& s) {
        Roofs::neverRemove = s.flag();
        Roofs::reset();
    }},
    {6023, [](ScriptRun& s) {  // pushes whether there is the memory for it
        const int particles = clamp(s.number(), 0, 2);
        const bool isEnough = GameShell::maxMemory >= 96;
        Preferences::setParticles(isEnough ? particles : 0);
        save();
        s.pushFlag(isEnough);
    }},
    {6024, [](ScriptRun& s) {
        Preferences::windowMode = choice(s.number());
        Preferences::write();
    }},
    {6028, [](ScriptRun& s) {
        Preferences::cursorsEnabled = s.number() != 0;
        Preferences::write();
    }},
    {6101, get<&Preferences::brightness>},
    {6102, [](ScriptRun& s) { s.pushFlag(SceneGraph::allLevelsAreVisible()); }},
    {6103, get<&Preferences::removeRoofsSelectively>},
    {6105, get<&Preferences::showGroundDecorations>},
    {6106, get<&Preferences::highDetailTextures>},
    {6107, get<&Preferences::manyIdleAnimations>},
    {6108, get<&Preferences::flickeringEffectsOn>},
    {6109, get<&Preferences::manyGroundTextures>},
    {6110, get<&Preferences::characterShadowsOn>},
    {6111, get<&Preferences::sceneryShadowsType>},
    {6112, get<&Preferences::highDetailLighting>},
    {6114, get<&Preferences::highWaterDetail>},
    {6115, get<&Preferences::fogEnabled>},
    {6116, get<&Preferences::antiAliasingMode>},
    {6117, get<&Preferences::stereo>},
    {6118, get<&Preferences::soundEffectVolume>},
    {6119, get<&Preferences::musicVolume>},
    {6120, get<&Preferences::ambientSoundsVolume>},
    {6121, [](ScriptRun& s) { s.pushFlag(GlRenderer::enabled && GlRenderer::arbMultisampleSupported); }},
    {6123, [](ScriptRun& s) { s.push(Preferences::getParticleSetting()); }},
    {6124, get<&Preferences::windowMode>},
    {6128, get<&Preferences::cursorsEnabled>},
    {6600, [](ScriptRun& s) {
        Preferences::keyboardCameraEnabled = s.flag();
        Preferences::write();
    }},
    {6601, get<&Preferences::keyboardCameraEnabled>},
    // Not in Java
    {SmaaMenu::OP_SET, [](ScriptRun& s) {
        const int preset = s.number();
        SmaaMenu::set(preset < 0 || preset > 4 ? platform::Smaa::OFF : (platform::Smaa::Preset)preset);
    }},
    {SmaaMenu::OP_GET, [](ScriptRun& s) { s.push((int)platform::Smaa::preset()); }},
    {SmaaMenu::OP_SUPPORTED, [](ScriptRun& s) { s.pushFlag(SmaaMenu::supported()); }},
};

// ---- The window --------------------------------------------------------------------------------

typedef std::vector<platform::DisplayModeInfo> Modes;

void leaveFullScreen() {
    if (GameShell::fullScreenFrame != nullptr) DisplayMode::setWindowMode(false, Preferences::favoriteWorlds, -1, -1);
}

Text settingsPage() {
    return Text("http://") + (client::modeWhere != 0 ? "www-wtqa" : "www") + ".runescape.com/l=" + Text::number(client::language) + "/a=" + Text::number(client::affiliate)
        + (client::settings != nullptr ? "/p=" + client::settings : Text("")) + "/";
}

int16_t orDefault(int value, int otherwise) { return (int16_t)value <= 0 ? (int16_t)otherwise : (int16_t)value; }

void setMenuStyle(ScriptRun& s) {
    const int* const n = s.numbers(11);
    MiniMenu::menuFillColor = n[0];
    MiniMenu::menuFillTransparency = n[1];
    MiniMenu::menuHighlightColor = n[2];
    MiniMenu::menuHighlightTransparency = n[3];
    MiniMenu::menuHeaderFillSpriteId = n[4];
    MiniMenu::menuHeaderEdgeSpriteId = n[5];
    MiniMenu::menuBottomFillSpriteId = n[6];
    MiniMenu::menuSideFillSpriteId = n[7];
    MiniMenu::menuBottomEdgeSpriteId = n[8];
    MiniMenu::menuTextColor = n[9];
    MiniMenu::menuHighlightTextColor = n[10];
    for (int i = 4; i <= 8; i++) client::js5Archive8->isFileReady(n[i]);  // asks for it, if not
    InterfaceList::useStyledMenu = true;
}

const ScriptInstruction WINDOW[] = {
    {5300, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        DisplayMode::setWindowMode(false, 3, n[0], n[1]);
        s.pushFlag(GameShell::fullScreenFrame != nullptr);
    }},
    {5301, [](ScriptRun&) { leaveFullScreen(); }},
    {5302, [](ScriptRun& s) { s.push((int)DisplayMode::fullScreenModes().size()); }},
    {5303, [](ScriptRun& s) {
        const int index = s.number();
        const Modes& modes = DisplayMode::fullScreenModes();
        if (index < 0 || index >= (int)modes.size()) throw jvm::IndexOutOfBoundsException();
        s.push(modes[index].width);
        s.push(modes[index].height);
    }},
    {5305, [](ScriptRun& s) {  // which of them is in the settings
        const Modes& modes = DisplayMode::fullScreenModes();
        const auto found = std::find_if(modes.begin(), modes.end(), [](const platform::DisplayModeInfo& mode) {
            return mode.width == Preferences::fullScreenWidth && mode.height == Preferences::fullScreenHeight;
        });
        s.push(found == modes.end() ? -1 : (int)(found - modes.begin()));
    }},
    {5306, [](ScriptRun& s) { s.push(DisplayMode::getWindowMode()); }},
    {5307, [](ScriptRun& s) { DisplayMode::setWindowMode(false, choice(s.number()), -1, -1); }},
    {5308, get<&Preferences::favoriteWorlds>},
    {5309, [](ScriptRun& s) {
        Preferences::favoriteWorlds = choice(s.number());
        Preferences::write();
    }},
    {5401, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        client::scriptRecolorPalette[n[0]] = (int16_t)colors::rgbToHsl(n[1]);
        ObjTypeList::models.clear();
        ObjTypeList::objectSpriteCache.clear();
        NpcTypeList::models.clear();
        NpcTypeList::headModels.clear();
        InterfaceList::redrawAll();
    }},
    {5411, [](ScriptRun&) {
        leaveFullScreen();
        if (GameShell::frame != nullptr) std::exit(0);
    }},
    {5419, [](ScriptRun& s) { s.push(Player::lastLogin == nullptr ? Text("") : Player::lastLogin->text()); }},
    {5420, [](ScriptRun& s) { s.push(0); }},
    {5421, [](ScriptRun& s) {
        leaveFullScreen();
        s.number();
        WebPage::open(settingsPage() + s.text());
    }},
    {5422, [](ScriptRun& s) {
        const int title = s.number();
        const Text* const t = s.texts(2);
        if (t[0].length() > 0) PlayerList::setTitle(PlayerList::titlesBefore, title, t[0]);
        if (t[1].length() > 0) PlayerList::setTitle(PlayerList::titlesAfter, title, t[1]);
    }},
    {5423, [](ScriptRun& s) { jvm::println(s.text().toUtf8()); }},
    {5424, setMenuStyle},
    {5425, [](ScriptRun&) {
        MiniMenu::clearSprites();
        InterfaceList::useStyledMenu = false;
    }},
    {5426, [](ScriptRun& s) { ScriptRunner::scriptCursorId = s.number(); }},
    {5427, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        MiniMap::useCursor = n[0];
        MiniMap::examineCursor = n[1];
    }},
    // How the scene fits into its component
    {6200, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        ScriptRunner::nearZoom = orDefault(n[0], 256);
        ScriptRunner::farZoom = orDefault(n[1], 205);
    }},
    {6201, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        ScriptRunner::minViewDistance = orDefault(n[0], 256);
        ScriptRunner::maxViewDistance = orDefault(n[1], 320);
    }},
    {6202, [](ScriptRun& s) {
        const int* const n = s.numbers(4);
        ScriptRunner::minZoom = orDefault(n[0], 1);
        ScriptRunner::maxZoom = std::max(orDefault(n[1], 32767), ScriptRunner::minZoom);
        ScriptRunner::minFov = orDefault(n[2], 1);
        ScriptRunner::maxFov = std::max(orDefault(n[3], 32767), ScriptRunner::minFov);
    }},
    {6203, [](ScriptRun& s) {
        ScriptRunner::calculateViewportBounds(InterfaceList::gameViewportComponent->width, 0, InterfaceList::gameViewportComponent->height, 0, false);
        s.push(ScriptRunner::viewportWidth);
        s.push(ScriptRunner::viewportHeight);
    }},
    {6204, [](ScriptRun& s) {
        s.push((int)ScriptRunner::minViewDistance);
        s.push((int)ScriptRunner::maxViewDistance);
    }},
    {6205, [](ScriptRun& s) {
        s.push((int)ScriptRunner::nearZoom);
        s.push((int)ScriptRunner::farZoom);
    }},
    {6405, [](ScriptRun& s) { s.pushFlag(false); }},  // whether a film with an advert was shown
    {6406, [](ScriptRun& s) { s.pushFlag(true); }},   // whether one is on: the original always finds that, without a web page
};

// ---- Logging in and the worlds -----------------------------------------------------------------

// Nothing is asked of a server.
bool isIdle() { return client::gameState == 10 && LoginManager::hopStep == 0 && LoginManager::step == 0 && CreateManager::step == 0; }
bool isIdleWithoutList() { return isIdle() && WorldList::step == 0; }

void pushWorld(ScriptRun& s, const World* world, int flagsOfNone) {
    static const WorldList::Country NOWHERE;
    const WorldList::Country& country = world == nullptr ? NOWHERE : WorldList::countryOf(*world);
    s.push(world == nullptr ? flagsOfNone : world->flags);
    s.push(world == nullptr ? Text("") : world->activity);
    s.push(country.flag);
    s.push(world == nullptr ? Text("") : country.name);
    s.push(world == nullptr ? 0 : world->players);
}

template <const World* (*NEXT)()> void pushNextWorld(ScriptRun& s) {
    const World* const world = NEXT();
    s.push(world == nullptr ? -1 : world->id);
    pushWorld(s, world, 0);
}

const ScriptInstruction LOGIN[] = {
    {5600, [](ScriptRun& s) {
        const Text* const t = s.texts(2);
        const int type = s.number();
        if (isIdleWithoutList()) LoginManager::startLogin(t[0], t[1], type);
    }},
    {5601, [](ScriptRun&) { LoginManager::continueDelayedLogin(); }},
    {5602, [](ScriptRun&) {
        if (LoginManager::step == 0) LoginManager::reply = -2;
    }},
    {5603, [](ScriptRun& s) {
        const int* const n = s.numbers(4);
        if (isIdleWithoutList()) CreateManager::checkInfo(n[2], n[3], n[0], n[1]);
    }},
    {5604, [](ScriptRun& s) {
        const Text name = s.text();
        if (isIdleWithoutList()) CreateManager::checkName(name.toBase37());
    }},
    {5605, [](ScriptRun& s) {
        const int* const n = s.numbers(4);
        const Text* const t = s.texts(2);
        if (isIdleWithoutList()) CreateManager::createAccount(n[0], n[3], n[1], t[1], t[0].toBase37(), n[2]);
    }},
    {5606, [](ScriptRun&) {
        if (CreateManager::step == 0) CreateManager::reply = -2;
    }},
    {5607, get<&LoginManager::reply>},
    {5608, get<&LoginManager::hopTime>},
    {5609, get<&CreateManager::reply>},
    {5610, [](ScriptRun& s) {
        const std::vector<Text>& names = CreateManager::suggestedNames;
        for (int i = 0; i < 5; i++) s.push(i < (int)names.size() ? names[i].toTitleCase() : Text(""));
        CreateManager::suggestedNames.clear();
    }},
    {5611, get<&LoginManager::disallowResult>},
    {6500, [](ScriptRun& s) { s.pushFlag(!isIdle() || WorldList::fetch() != -1); }},
    {6501, pushNextWorld<WorldList::first>},
    {6502, pushNextWorld<WorldList::next>},
    {6503, [](ScriptRun& s) {
        const int world = s.number();
        s.pushFlag(isIdle() && WorldList::hopWorld(world));
    }},
    {6504, [](ScriptRun& s) {
        Preferences::lastWorldId = s.number();
        Preferences::write();
    }},
    {6505, get<&Preferences::lastWorldId>},
    {6506, [](ScriptRun& s) { pushWorld(s, WorldList::find(s.number()), -1); }},
    {6507, [](ScriptRun& s) {
        const int* const n = s.numbers(4);
        WorldList::sort(n[0], n[1] == 1, n[2], n[3] == 1);
    }},
};

} // namespace

void addSettingInstructions(ScriptInstructions& to) {
    to.add(SETTING);
    to.add(WINDOW);
    to.add(LOGIN);
}

} // namespace rt4
