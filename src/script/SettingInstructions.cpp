// The instructions about the client: its settings, the window, logging in and the list of worlds.
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <vector>

#include "audio/MusicPlayer.h"
#include "client/Archives.h"
#include "core/ErrorLog.h"
#include "core/Errors.h"
#include "cache/Js5.h"
#include "client/GameShell.h"
#include "client/Client.h"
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
#include "ui/Component.h"
#include "ui/DisplayMode.h"
#include "ui/GameView.h"
#include "ui/InterfaceList.h"
#include "ui/MiniMap.h"
#include "ui/MiniMenu.h"
#include "ui/SmaaMenu.h"
#include "ui/ScreenAreas.h"
#include "ui/MouseCursor.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/Roofs.h"
#include "world/SceneGraph.h"
#include "world/User.h"

namespace rt4 {

namespace {

int clamp(int value, int least, int most) { return value < least ? least : value > most ? most : value; }

// One of three choices; the first if it's none of them.
int choice(int value) { return value < 0 || value > 2 ? 0 : value; }


// ---- Settings ----------------------------------------------------------------------------------

void save(Client& client) {
    client.preferences.write();
    client.preferences.sentToServer = false;
}

void set(ScriptRun& s, bool& flag) {
    flag = s.flag();
    save(s.client);
}

// The map is made anew, for what it's made with has changed.
void remakeScene(Client& client) {
    if (client.state == Client::TITLE && client.gl.enabled) client.setState(Client::LOADING_TITLE_MAP);
    if (client.state == Client::PLAYING) client.setState(Client::LOADING_MAP);
}

const ScriptInstruction SETTING[] = {
    {6001, [](ScriptRun& s) {
        s.client.preferences.brightness = clamp(s.number(), 1, 4);
        if (!s.client.gl.enabled || !s.client.preferences.highDetailLighting) s.client.displayMode.useBrightness();
        if (s.client.gl.enabled) {
            s.client.atmosphere.finishFade();
            if (!s.client.preferences.highDetailLighting) remakeScene(s.client);
        }
        s.client.objTypes.objectSpriteCache.clear();
        save(s.client);
    }},
    {6002, [](ScriptRun& s) {
        s.client.preferences.setAllVisibleLevels(s.flag());
        s.client.locTypes.clear();
        remakeScene(s.client);
        s.client.roofs.reset();
        save(s.client);
    }},
    {6003, [](ScriptRun& s) {
        s.client.preferences.removeRoofsSelectively = s.flag();
        s.client.roofs.reset();
        save(s.client);
    }},
    {6005, [](ScriptRun& s) {
        s.client.preferences.showGroundDecorations = s.flag();
        remakeScene(s.client);
        save(s.client);
    }},
    {6006, [](ScriptRun& s) {
        s.client.preferences.highDetailTextures = s.flag();
        s.client.rasteriser.textures->setLowDetail(!s.client.preferences.highDetailTextures);
        save(s.client);
    }},
    {6007, [](ScriptRun& s) { set(s, s.client.preferences.manyIdleAnimations); }},
    {6008, [](ScriptRun& s) { set(s, s.client.preferences.flickeringEffectsOn); }},
    {6009, [](ScriptRun& s) { set(s, s.client.preferences.manyGroundTextures); }},
    {6010, [](ScriptRun& s) { set(s, s.client.preferences.characterShadowsOn); }},
    {6011, [](ScriptRun& s) {
        s.client.preferences.sceneryShadowsType = choice(s.number());
        save(s.client);
    }},
    {6012, [](ScriptRun& s) {
        if (s.client.gl.enabled) s.client.materials.clear();
        s.client.preferences.highDetailLighting = s.flag();
        s.client.displayMode.useBrightness();
        remakeScene(s.client);
        save(s.client);
    }},
    {6014, [](ScriptRun& s) {
        s.client.preferences.highWaterDetail = s.flag();
        if (s.client.gl.enabled) remakeScene(s.client);
        save(s.client);
    }},
    {6015, [](ScriptRun& s) {
        s.client.preferences.fogEnabled = s.flag();
        if (s.client.gl.enabled) s.client.atmosphere.finishFade();
        save(s.client);
    }},
    {6016, [](ScriptRun& s) {
        const int mode = s.number();
        if (s.client.gl.enabled) s.client.replaceCanvas = true;
        s.client.preferences.antiAliasingMode = choice(mode);
    }},
    {6017, [](ScriptRun& s) {
        s.client.preferences.stereo = s.flag();
        s.client.reopenAudio();
        save(s.client);
    }},
    {6018, [](ScriptRun& s) {
        s.client.preferences.soundEffectVolume = clamp(s.number(), 0, 127);
        save(s.client);
    }},
    {6019, [](ScriptRun& s) {
        const int volume = clamp(s.number(), 0, 255);
        if (volume != s.client.preferences.musicVolume) s.client.musicPlayer.setVolume(volume);
        save(s.client);
    }},
    {6020, [](ScriptRun& s) {
        s.client.preferences.ambientSoundsVolume = clamp(s.number(), 0, 127);
        save(s.client);
    }},
    {6021, [](ScriptRun& s) {
        s.client.roofs.neverRemove = s.flag();
        s.client.roofs.reset();
    }},
    {6023, [](ScriptRun& s) {  // pushes whether there is the memory for it
        s.client.preferences.particles = clamp(s.number(), 0, 2);
        save(s.client);
        s.pushFlag(true);
    }},
    {6024, [](ScriptRun& s) {
        s.client.preferences.nextAntiAliasingMode = choice(s.number());
        s.client.preferences.write();
    }},
    {6028, [](ScriptRun& s) {
        s.client.preferences.cursorsEnabled = s.number() != 0;
        s.client.preferences.write();
    }},
    {6101, [](ScriptRun& s) { s.push(s.client.preferences.brightness); }},
    {6102, [](ScriptRun& s) { s.pushFlag(s.client.scene.allLevelsAreVisible()); }},
    {6103, [](ScriptRun& s) { s.pushFlag(s.client.preferences.removeRoofsSelectively); }},
    {6105, [](ScriptRun& s) { s.pushFlag(s.client.preferences.showGroundDecorations); }},
    {6106, [](ScriptRun& s) { s.pushFlag(s.client.preferences.highDetailTextures); }},
    {6107, [](ScriptRun& s) { s.pushFlag(s.client.preferences.manyIdleAnimations); }},
    {6108, [](ScriptRun& s) { s.pushFlag(s.client.preferences.flickeringEffectsOn); }},
    {6109, [](ScriptRun& s) { s.pushFlag(s.client.preferences.manyGroundTextures); }},
    {6110, [](ScriptRun& s) { s.pushFlag(s.client.preferences.characterShadowsOn); }},
    {6111, [](ScriptRun& s) { s.push(s.client.preferences.sceneryShadowsType); }},
    {6112, [](ScriptRun& s) { s.pushFlag(s.client.preferences.highDetailLighting); }},
    {6114, [](ScriptRun& s) { s.pushFlag(s.client.preferences.highWaterDetail); }},
    {6115, [](ScriptRun& s) { s.pushFlag(s.client.preferences.fogEnabled); }},
    {6116, [](ScriptRun& s) { s.push(s.client.preferences.antiAliasingMode); }},
    {6117, [](ScriptRun& s) { s.pushFlag(s.client.preferences.stereo); }},
    {6118, [](ScriptRun& s) { s.push(s.client.preferences.soundEffectVolume); }},
    {6119, [](ScriptRun& s) { s.push(s.client.preferences.musicVolume); }},
    {6120, [](ScriptRun& s) { s.push(s.client.preferences.ambientSoundsVolume); }},
    {6121, [](ScriptRun& s) { s.pushFlag(s.client.gl.enabled && s.client.gl.arbMultisampleSupported); }},
    {6123, [](ScriptRun& s) { s.push(s.client.preferences.particles); }},
    {6124, [](ScriptRun& s) { s.push(s.client.preferences.nextAntiAliasingMode); }},
    {6128, [](ScriptRun& s) { s.pushFlag(s.client.preferences.cursorsEnabled); }},
    {6600, [](ScriptRun& s) {
        s.client.preferences.keyboardCameraEnabled = s.flag();
        s.client.preferences.write();
    }},
    {6601, [](ScriptRun& s) { s.pushFlag(s.client.preferences.keyboardCameraEnabled); }},
    // Not in the original
    {SmaaMenu::OP_SET, [](ScriptRun& s) {
        const int preset = s.number();
        s.client.smaaMenu.set(preset < 0 || preset > 4 ? platform::Smaa::OFF : (platform::Smaa::Preset)preset);
    }},
    {SmaaMenu::OP_GET, [](ScriptRun& s) { s.push((int)platform::Smaa::preset()); }},
    {SmaaMenu::OP_SUPPORTED, [](ScriptRun& s) { s.pushFlag(s.client.smaaMenu.supported()); }},
};

// ---- The window --------------------------------------------------------------------------------

typedef std::vector<platform::DisplayModeInfo> Modes;

void leaveFullScreen(Client& client) {
    if (client.fullScreenWindow != nullptr) client.displayMode.setWindowMode(false, client.preferences.windowMode, -1, -1);
}

Text settingsPage(Client& client) {
    return Text("http://") + (client.modeWhere != 0 ? "www-wtqa" : "www") + ".runescape.com/l=" + Text::number(client.language) + "/a=" + Text::number(client.affiliate)
        + (client.settings != nullptr ? "/p=" + client.settings : Text("")) + "/";
}

int16_t orDefault(int value, int otherwise) { return (int16_t)value <= 0 ? (int16_t)otherwise : (int16_t)value; }

void setMenuStyle(ScriptRun& s) {
    const int* const n = s.numbers(11);
    s.client.miniMenu.style = {n[0], n[1], n[2], n[3], n[4], n[5], n[6], n[7], n[8], n[9], n[10]};
    for (int i = 4; i <= 8; i++) s.client.archives.all[Archives::SPRITES]->isFileReady(n[i]);  // asks for it, if not
    s.client.miniMenu.isStyled = true;
}

const ScriptInstruction WINDOW[] = {
    {5300, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        s.client.displayMode.setWindowMode(false, 3, n[0], n[1]);
        s.pushFlag(s.client.fullScreenWindow != nullptr);
    }},
    {5301, [](ScriptRun& s) { leaveFullScreen(s.client); }},
    {5302, [](ScriptRun& s) { s.push((int)s.client.displayMode.fullScreenModes().size()); }},
    {5303, [](ScriptRun& s) {
        const int index = s.number();
        const Modes& modes = s.client.displayMode.fullScreenModes();
        if (index < 0 || index >= (int)modes.size()) throw BoundsError();
        s.push(modes[index].width);
        s.push(modes[index].height);
    }},
    {5305, [](ScriptRun& s) {  // which of them is in the settings
        const Modes& modes = s.client.displayMode.fullScreenModes();
        const auto found = std::find_if(modes.begin(), modes.end(), [&s](const platform::DisplayModeInfo& mode) {
            return mode.width == s.client.preferences.fullScreenWidth && mode.height == s.client.preferences.fullScreenHeight;
        });
        s.push(found == modes.end() ? -1 : (int)(found - modes.begin()));
    }},
    {5306, [](ScriptRun& s) { s.push(s.client.displayMode.getWindowMode()); }},
    {5307, [](ScriptRun& s) { s.client.displayMode.setWindowMode(false, choice(s.number()), -1, -1); }},
    {5308, [](ScriptRun& s) { s.push(s.client.preferences.windowMode); }},
    {5309, [](ScriptRun& s) {
        s.client.preferences.windowMode = choice(s.number());
        s.client.preferences.write();
    }},
    {5401, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        s.client.recolorPalette.at(n[0]) = (int16_t)colors::rgbToHsl(n[1]);
        s.client.objTypes.models.clear();
        s.client.objTypes.objectSpriteCache.clear();
        s.client.npcTypes.models.clear();
        s.client.npcTypes.headModels.clear();
        s.client.screenAreas.redrawAll();
    }},
    {5411, [](ScriptRun& s) {
        leaveFullScreen(s.client);
        if (s.client.mainWindow != nullptr) std::exit(0);
    }},
    {5419, [](ScriptRun& s) { s.push(s.client.user.lastLogin == nullptr ? Text("") : s.client.user.lastLogin->text()); }},
    {5420, [](ScriptRun& s) { s.push(0); }},
    {5421, [](ScriptRun& s) {
        leaveFullScreen(s.client);
        s.number();
        WebPage::open(settingsPage(s.client) + s.text());
    }},
    {5422, [](ScriptRun& s) {
        const int title = s.number();
        const Text* const t = s.texts(2);
        if (t[0].length() > 0) s.client.players.setTitle(s.client.players.titlesBefore, title, t[0]);
        if (t[1].length() > 0) s.client.players.setTitle(s.client.players.titlesAfter, title, t[1]);
    }},
    {5423, [](ScriptRun& s) { printLine(s.text().toUtf8()); }},
    {5424, setMenuStyle},
    {5425, [](ScriptRun& s) {
        s.client.miniMenu.clearSprites();
        s.client.miniMenu.isStyled = false;
    }},
    {5426, [](ScriptRun& s) { s.client.mouseCursor.ofScripts = s.number(); }},
    {5427, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        s.client.miniMenu.useCursor = n[0];
        s.client.miniMenu.examineCursor = n[1];
    }},
    // How the scene fits into its component
    {6200, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        s.client.gameView.limits.nearZoom = orDefault(n[0], 256);
        s.client.gameView.limits.farZoom = orDefault(n[1], 205);
    }},
    {6201, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        s.client.gameView.limits.minDistance = orDefault(n[0], 256);
        s.client.gameView.limits.maxDistance = orDefault(n[1], 320);
    }},
    {6202, [](ScriptRun& s) {
        const int* const n = s.numbers(4);
        s.client.gameView.limits.minZoom = orDefault(n[0], 1);
        s.client.gameView.limits.maxZoom = std::max(orDefault(n[1], 32767), s.client.gameView.limits.minZoom);
        s.client.gameView.limits.minFov = orDefault(n[2], 1);
        s.client.gameView.limits.maxFov = std::max(orDefault(n[3], 32767), s.client.gameView.limits.minFov);
    }},
    {6203, [](ScriptRun& s) {
        s.client.gameView.fit(0, 0, s.client.interfaces.gameViewportComponent->width, s.client.interfaces.gameViewportComponent->height, false);
        s.push(s.client.gameView.width);
        s.push(s.client.gameView.height);
    }},
    {6204, [](ScriptRun& s) {
        s.push((int)s.client.gameView.limits.minDistance);
        s.push((int)s.client.gameView.limits.maxDistance);
    }},
    {6205, [](ScriptRun& s) {
        s.push((int)s.client.gameView.limits.nearZoom);
        s.push((int)s.client.gameView.limits.farZoom);
    }},
    {6405, [](ScriptRun& s) { s.pushFlag(false); }},  // whether a film with an advert was shown
    {6406, [](ScriptRun& s) { s.pushFlag(true); }},   // whether one is on: the original always finds that, without a web page
};

// ---- Logging in and the worlds -----------------------------------------------------------------

// Nothing is asked of a server.
bool isIdle(Client& client) { return client.state == Client::TITLE && client.login.hopStep == 0 && client.login.step == 0 && client.accountCreation.step == 0; }
bool isIdleWithoutList(Client& client) { return isIdle(client) && client.worlds.step == 0; }

void pushWorld(ScriptRun& s, const World* world, int flagsOfNone) {
    static const WorldList::Country NOWHERE;
    const WorldList::Country& country = world == nullptr ? NOWHERE : s.client.worlds.countryOf(*world);
    s.push(world == nullptr ? flagsOfNone : world->flags);
    s.push(world == nullptr ? Text("") : world->activity);
    s.push(country.flag);
    s.push(world == nullptr ? Text("") : country.name);
    s.push(world == nullptr ? 0 : world->players);
}

void pushNextWorld(ScriptRun& s, const World* world) {
    s.push(world == nullptr ? -1 : world->id);
    pushWorld(s, world, 0);
}

const ScriptInstruction LOGIN[] = {
    {5600, [](ScriptRun& s) {
        const Text* const t = s.texts(2);
        const int type = s.number();
        if (isIdleWithoutList(s.client)) s.client.login.startLogin(t[0], t[1], type);
    }},
    {5601, [](ScriptRun& s) { s.client.login.continueDelayedLogin(); }},
    {5602, [](ScriptRun& s) {
        if (s.client.login.step == 0) s.client.login.reply = -2;
    }},
    {5603, [](ScriptRun& s) {
        const int* const n = s.numbers(4);
        if (isIdleWithoutList(s.client)) s.client.accountCreation.checkInfo(n[2], n[3], n[0], n[1]);
    }},
    {5604, [](ScriptRun& s) {
        const Text name = s.text();
        if (isIdleWithoutList(s.client)) s.client.accountCreation.checkName(name.toBase37());
    }},
    {5605, [](ScriptRun& s) {
        const int* const n = s.numbers(4);
        const Text* const t = s.texts(2);
        if (isIdleWithoutList(s.client)) s.client.accountCreation.createAccount(n[0], n[3], n[1], t[1], t[0].toBase37(), n[2]);
    }},
    {5606, [](ScriptRun& s) {
        if (s.client.accountCreation.step == 0) s.client.accountCreation.reply = -2;
    }},
    {5607, [](ScriptRun& s) { s.push(s.client.login.reply); }},
    {5608, [](ScriptRun& s) { s.push(s.client.login.hopTime); }},
    {5609, [](ScriptRun& s) { s.push(s.client.accountCreation.reply); }},
    {5610, [](ScriptRun& s) {
        const std::vector<Text>& names = s.client.accountCreation.suggestedNames;
        for (int i = 0; i < 5; i++) s.push(i < (int)names.size() ? names[i].toTitleCase() : Text(""));
        s.client.accountCreation.suggestedNames.clear();
    }},
    {5611, [](ScriptRun& s) { s.push(s.client.login.disallowResult); }},
    {6500, [](ScriptRun& s) { s.pushFlag(!isIdle(s.client) || s.client.worlds.fetch() != -1); }},
    {6501, [](ScriptRun& s) { pushNextWorld(s, s.client.worlds.first()); }},
    {6502, [](ScriptRun& s) { pushNextWorld(s, s.client.worlds.next()); }},
    {6503, [](ScriptRun& s) {
        const int world = s.number();
        s.pushFlag(isIdle(s.client) && s.client.worlds.hopWorld(world));
    }},
    {6504, [](ScriptRun& s) {
        s.client.preferences.lastWorldId = s.number();
        s.client.preferences.write();
    }},
    {6505, [](ScriptRun& s) { s.push(s.client.preferences.lastWorldId); }},
    {6506, [](ScriptRun& s) { pushWorld(s, s.client.worlds.find(s.number()), -1); }},
    {6507, [](ScriptRun& s) {
        const int* const n = s.numbers(4);
        s.client.worlds.sort(n[0], n[1] == 1, n[2], n[3] == 1);
    }},
};

} // namespace

void addSettingInstructions(ScriptInstructions& to) {
    to.add(SETTING);
    to.add(WINDOW);
    to.add(LOGIN);
}

} // namespace rt4
