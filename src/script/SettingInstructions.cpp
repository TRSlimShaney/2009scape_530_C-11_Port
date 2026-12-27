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

void save() {
    theClient().preferences.write();
    theClient().preferences.sentToServer = false;
}

void set(ScriptRun& s, bool& flag) {
    flag = s.flag();
    save();
}

// The map is made anew, for what it's made with has changed.
void remakeScene() {
    if (theClient().state == Client::TITLE && theClient().gl.enabled) theClient().setState(Client::LOADING_TITLE_MAP);
    if (theClient().state == Client::PLAYING) theClient().setState(Client::LOADING_MAP);
}

const ScriptInstruction SETTING[] = {
    {6001, [](ScriptRun& s) {
        theClient().preferences.brightness = clamp(s.number(), 1, 4);
        if (!theClient().gl.enabled || !theClient().preferences.highDetailLighting) theClient().displayMode.useBrightness();
        if (theClient().gl.enabled) {
            theClient().atmosphere.finishFade();
            if (!theClient().preferences.highDetailLighting) remakeScene();
        }
        theClient().objTypes.objectSpriteCache.clear();
        save();
    }},
    {6002, [](ScriptRun& s) {
        theClient().preferences.setAllVisibleLevels(s.flag());
        theClient().locTypes.clear();
        remakeScene();
        theClient().roofs.reset();
        save();
    }},
    {6003, [](ScriptRun& s) {
        theClient().preferences.removeRoofsSelectively = s.flag();
        theClient().roofs.reset();
        save();
    }},
    {6005, [](ScriptRun& s) {
        theClient().preferences.showGroundDecorations = s.flag();
        remakeScene();
        save();
    }},
    {6006, [](ScriptRun& s) {
        theClient().preferences.highDetailTextures = s.flag();
        theClient().rasteriser.textures->setLowDetail(!theClient().preferences.highDetailTextures);
        save();
    }},
    {6007, [](ScriptRun& s) { set(s, theClient().preferences.manyIdleAnimations); }},
    {6008, [](ScriptRun& s) { set(s, theClient().preferences.flickeringEffectsOn); }},
    {6009, [](ScriptRun& s) { set(s, theClient().preferences.manyGroundTextures); }},
    {6010, [](ScriptRun& s) { set(s, theClient().preferences.characterShadowsOn); }},
    {6011, [](ScriptRun& s) {
        theClient().preferences.sceneryShadowsType = choice(s.number());
        save();
    }},
    {6012, [](ScriptRun& s) {
        if (theClient().gl.enabled) theClient().materials.clear();
        theClient().preferences.highDetailLighting = s.flag();
        theClient().displayMode.useBrightness();
        remakeScene();
        save();
    }},
    {6014, [](ScriptRun& s) {
        theClient().preferences.highWaterDetail = s.flag();
        if (theClient().gl.enabled) remakeScene();
        save();
    }},
    {6015, [](ScriptRun& s) {
        theClient().preferences.fogEnabled = s.flag();
        if (theClient().gl.enabled) theClient().atmosphere.finishFade();
        save();
    }},
    {6016, [](ScriptRun& s) {
        const int mode = s.number();
        if (theClient().gl.enabled) theClient().replaceCanvas = true;
        theClient().preferences.antiAliasingMode = choice(mode);
    }},
    {6017, [](ScriptRun& s) {
        theClient().preferences.stereo = s.flag();
        theClient().reopenAudio();
        save();
    }},
    {6018, [](ScriptRun& s) {
        theClient().preferences.soundEffectVolume = clamp(s.number(), 0, 127);
        save();
    }},
    {6019, [](ScriptRun& s) {
        const int volume = clamp(s.number(), 0, 255);
        if (volume != theClient().preferences.musicVolume) theClient().musicPlayer.setVolume(volume);
        save();
    }},
    {6020, [](ScriptRun& s) {
        theClient().preferences.ambientSoundsVolume = clamp(s.number(), 0, 127);
        save();
    }},
    {6021, [](ScriptRun& s) {
        theClient().roofs.neverRemove = s.flag();
        theClient().roofs.reset();
    }},
    {6023, [](ScriptRun& s) {  // pushes whether there is the memory for it
        theClient().preferences.particles = clamp(s.number(), 0, 2);
        save();
        s.pushFlag(true);
    }},
    {6024, [](ScriptRun& s) {
        theClient().preferences.nextAntiAliasingMode = choice(s.number());
        theClient().preferences.write();
    }},
    {6028, [](ScriptRun& s) {
        theClient().preferences.cursorsEnabled = s.number() != 0;
        theClient().preferences.write();
    }},
    {6101, [](ScriptRun& s) { s.push(theClient().preferences.brightness); }},
    {6102, [](ScriptRun& s) { s.pushFlag(theClient().scene.allLevelsAreVisible()); }},
    {6103, [](ScriptRun& s) { s.pushFlag(theClient().preferences.removeRoofsSelectively); }},
    {6105, [](ScriptRun& s) { s.pushFlag(theClient().preferences.showGroundDecorations); }},
    {6106, [](ScriptRun& s) { s.pushFlag(theClient().preferences.highDetailTextures); }},
    {6107, [](ScriptRun& s) { s.pushFlag(theClient().preferences.manyIdleAnimations); }},
    {6108, [](ScriptRun& s) { s.pushFlag(theClient().preferences.flickeringEffectsOn); }},
    {6109, [](ScriptRun& s) { s.pushFlag(theClient().preferences.manyGroundTextures); }},
    {6110, [](ScriptRun& s) { s.pushFlag(theClient().preferences.characterShadowsOn); }},
    {6111, [](ScriptRun& s) { s.push(theClient().preferences.sceneryShadowsType); }},
    {6112, [](ScriptRun& s) { s.pushFlag(theClient().preferences.highDetailLighting); }},
    {6114, [](ScriptRun& s) { s.pushFlag(theClient().preferences.highWaterDetail); }},
    {6115, [](ScriptRun& s) { s.pushFlag(theClient().preferences.fogEnabled); }},
    {6116, [](ScriptRun& s) { s.push(theClient().preferences.antiAliasingMode); }},
    {6117, [](ScriptRun& s) { s.pushFlag(theClient().preferences.stereo); }},
    {6118, [](ScriptRun& s) { s.push(theClient().preferences.soundEffectVolume); }},
    {6119, [](ScriptRun& s) { s.push(theClient().preferences.musicVolume); }},
    {6120, [](ScriptRun& s) { s.push(theClient().preferences.ambientSoundsVolume); }},
    {6121, [](ScriptRun& s) { s.pushFlag(theClient().gl.enabled && theClient().gl.arbMultisampleSupported); }},
    {6123, [](ScriptRun& s) { s.push(theClient().preferences.particles); }},
    {6124, [](ScriptRun& s) { s.push(theClient().preferences.nextAntiAliasingMode); }},
    {6128, [](ScriptRun& s) { s.pushFlag(theClient().preferences.cursorsEnabled); }},
    {6600, [](ScriptRun& s) {
        theClient().preferences.keyboardCameraEnabled = s.flag();
        theClient().preferences.write();
    }},
    {6601, [](ScriptRun& s) { s.pushFlag(theClient().preferences.keyboardCameraEnabled); }},
    // Not in the original
    {SmaaMenu::OP_SET, [](ScriptRun& s) {
        const int preset = s.number();
        theClient().smaaMenu.set(preset < 0 || preset > 4 ? platform::Smaa::OFF : (platform::Smaa::Preset)preset);
    }},
    {SmaaMenu::OP_GET, [](ScriptRun& s) { s.push((int)platform::Smaa::preset()); }},
    {SmaaMenu::OP_SUPPORTED, [](ScriptRun& s) { s.pushFlag(theClient().smaaMenu.supported()); }},
};

// ---- The window --------------------------------------------------------------------------------

typedef std::vector<platform::DisplayModeInfo> Modes;

void leaveFullScreen() {
    if (theClient().fullScreenWindow != nullptr) theClient().displayMode.setWindowMode(false, theClient().preferences.windowMode, -1, -1);
}

Text settingsPage() {
    return Text("http://") + (theClient().modeWhere != 0 ? "www-wtqa" : "www") + ".runescape.com/l=" + Text::number(theClient().language) + "/a=" + Text::number(theClient().affiliate)
        + (theClient().settings != nullptr ? "/p=" + theClient().settings : Text("")) + "/";
}

int16_t orDefault(int value, int otherwise) { return (int16_t)value <= 0 ? (int16_t)otherwise : (int16_t)value; }

void setMenuStyle(ScriptRun& s) {
    const int* const n = s.numbers(11);
    theClient().miniMenu.style = {n[0], n[1], n[2], n[3], n[4], n[5], n[6], n[7], n[8], n[9], n[10]};
    for (int i = 4; i <= 8; i++) theClient().archives.all[Archives::SPRITES]->isFileReady(n[i]);  // asks for it, if not
    theClient().miniMenu.isStyled = true;
}

const ScriptInstruction WINDOW[] = {
    {5300, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        theClient().displayMode.setWindowMode(false, 3, n[0], n[1]);
        s.pushFlag(theClient().fullScreenWindow != nullptr);
    }},
    {5301, [](ScriptRun&) { leaveFullScreen(); }},
    {5302, [](ScriptRun& s) { s.push((int)theClient().displayMode.fullScreenModes().size()); }},
    {5303, [](ScriptRun& s) {
        const int index = s.number();
        const Modes& modes = theClient().displayMode.fullScreenModes();
        if (index < 0 || index >= (int)modes.size()) throw BoundsError();
        s.push(modes[index].width);
        s.push(modes[index].height);
    }},
    {5305, [](ScriptRun& s) {  // which of them is in the settings
        const Modes& modes = theClient().displayMode.fullScreenModes();
        const auto found = std::find_if(modes.begin(), modes.end(), [](const platform::DisplayModeInfo& mode) {
            return mode.width == theClient().preferences.fullScreenWidth && mode.height == theClient().preferences.fullScreenHeight;
        });
        s.push(found == modes.end() ? -1 : (int)(found - modes.begin()));
    }},
    {5306, [](ScriptRun& s) { s.push(theClient().displayMode.getWindowMode()); }},
    {5307, [](ScriptRun& s) { theClient().displayMode.setWindowMode(false, choice(s.number()), -1, -1); }},
    {5308, [](ScriptRun& s) { s.push(theClient().preferences.windowMode); }},
    {5309, [](ScriptRun& s) {
        theClient().preferences.windowMode = choice(s.number());
        theClient().preferences.write();
    }},
    {5401, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        theClient().recolorPalette.at(n[0]) = (int16_t)colors::rgbToHsl(n[1]);
        theClient().objTypes.models.clear();
        theClient().objTypes.objectSpriteCache.clear();
        theClient().npcTypes.models.clear();
        theClient().npcTypes.headModels.clear();
        theClient().screenAreas.redrawAll();
    }},
    {5411, [](ScriptRun&) {
        leaveFullScreen();
        if (theClient().mainWindow != nullptr) std::exit(0);
    }},
    {5419, [](ScriptRun& s) { s.push(theClient().user.lastLogin == nullptr ? Text("") : theClient().user.lastLogin->text()); }},
    {5420, [](ScriptRun& s) { s.push(0); }},
    {5421, [](ScriptRun& s) {
        leaveFullScreen();
        s.number();
        WebPage::open(settingsPage() + s.text());
    }},
    {5422, [](ScriptRun& s) {
        const int title = s.number();
        const Text* const t = s.texts(2);
        if (t[0].length() > 0) theClient().players.setTitle(theClient().players.titlesBefore, title, t[0]);
        if (t[1].length() > 0) theClient().players.setTitle(theClient().players.titlesAfter, title, t[1]);
    }},
    {5423, [](ScriptRun& s) { printLine(s.text().toUtf8()); }},
    {5424, setMenuStyle},
    {5425, [](ScriptRun&) {
        theClient().miniMenu.clearSprites();
        theClient().miniMenu.isStyled = false;
    }},
    {5426, [](ScriptRun& s) { theClient().mouseCursor.ofScripts = s.number(); }},
    {5427, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        theClient().miniMenu.useCursor = n[0];
        theClient().miniMenu.examineCursor = n[1];
    }},
    // How the scene fits into its component
    {6200, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        theClient().gameView.limits.nearZoom = orDefault(n[0], 256);
        theClient().gameView.limits.farZoom = orDefault(n[1], 205);
    }},
    {6201, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        theClient().gameView.limits.minDistance = orDefault(n[0], 256);
        theClient().gameView.limits.maxDistance = orDefault(n[1], 320);
    }},
    {6202, [](ScriptRun& s) {
        const int* const n = s.numbers(4);
        theClient().gameView.limits.minZoom = orDefault(n[0], 1);
        theClient().gameView.limits.maxZoom = std::max(orDefault(n[1], 32767), theClient().gameView.limits.minZoom);
        theClient().gameView.limits.minFov = orDefault(n[2], 1);
        theClient().gameView.limits.maxFov = std::max(orDefault(n[3], 32767), theClient().gameView.limits.minFov);
    }},
    {6203, [](ScriptRun& s) {
        theClient().gameView.fit(0, 0, theClient().interfaces.gameViewportComponent->width, theClient().interfaces.gameViewportComponent->height, false);
        s.push(theClient().gameView.width);
        s.push(theClient().gameView.height);
    }},
    {6204, [](ScriptRun& s) {
        s.push((int)theClient().gameView.limits.minDistance);
        s.push((int)theClient().gameView.limits.maxDistance);
    }},
    {6205, [](ScriptRun& s) {
        s.push((int)theClient().gameView.limits.nearZoom);
        s.push((int)theClient().gameView.limits.farZoom);
    }},
    {6405, [](ScriptRun& s) { s.pushFlag(false); }},  // whether a film with an advert was shown
    {6406, [](ScriptRun& s) { s.pushFlag(true); }},   // whether one is on: the original always finds that, without a web page
};

// ---- Logging in and the worlds -----------------------------------------------------------------

// Nothing is asked of a server.
bool isIdle() { return theClient().state == Client::TITLE && theClient().login.hopStep == 0 && theClient().login.step == 0 && theClient().accountCreation.step == 0; }
bool isIdleWithoutList() { return isIdle() && theClient().worlds.step == 0; }

void pushWorld(ScriptRun& s, const World* world, int flagsOfNone) {
    static const WorldList::Country NOWHERE;
    const WorldList::Country& country = world == nullptr ? NOWHERE : theClient().worlds.countryOf(*world);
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
        if (isIdleWithoutList()) theClient().login.startLogin(t[0], t[1], type);
    }},
    {5601, [](ScriptRun&) { theClient().login.continueDelayedLogin(); }},
    {5602, [](ScriptRun&) {
        if (theClient().login.step == 0) theClient().login.reply = -2;
    }},
    {5603, [](ScriptRun& s) {
        const int* const n = s.numbers(4);
        if (isIdleWithoutList()) theClient().accountCreation.checkInfo(n[2], n[3], n[0], n[1]);
    }},
    {5604, [](ScriptRun& s) {
        const Text name = s.text();
        if (isIdleWithoutList()) theClient().accountCreation.checkName(name.toBase37());
    }},
    {5605, [](ScriptRun& s) {
        const int* const n = s.numbers(4);
        const Text* const t = s.texts(2);
        if (isIdleWithoutList()) theClient().accountCreation.createAccount(n[0], n[3], n[1], t[1], t[0].toBase37(), n[2]);
    }},
    {5606, [](ScriptRun&) {
        if (theClient().accountCreation.step == 0) theClient().accountCreation.reply = -2;
    }},
    {5607, [](ScriptRun& s) { s.push(theClient().login.reply); }},
    {5608, [](ScriptRun& s) { s.push(theClient().login.hopTime); }},
    {5609, [](ScriptRun& s) { s.push(theClient().accountCreation.reply); }},
    {5610, [](ScriptRun& s) {
        const std::vector<Text>& names = theClient().accountCreation.suggestedNames;
        for (int i = 0; i < 5; i++) s.push(i < (int)names.size() ? names[i].toTitleCase() : Text(""));
        theClient().accountCreation.suggestedNames.clear();
    }},
    {5611, [](ScriptRun& s) { s.push(theClient().login.disallowResult); }},
    {6500, [](ScriptRun& s) { s.pushFlag(!isIdle() || theClient().worlds.fetch() != -1); }},
    {6501, [](ScriptRun& s) { pushNextWorld(s, theClient().worlds.first()); }},
    {6502, [](ScriptRun& s) { pushNextWorld(s, theClient().worlds.next()); }},
    {6503, [](ScriptRun& s) {
        const int world = s.number();
        s.pushFlag(isIdle() && theClient().worlds.hopWorld(world));
    }},
    {6504, [](ScriptRun& s) {
        theClient().preferences.lastWorldId = s.number();
        theClient().preferences.write();
    }},
    {6505, [](ScriptRun& s) { s.push(theClient().preferences.lastWorldId); }},
    {6506, [](ScriptRun& s) { pushWorld(s, theClient().worlds.find(s.number()), -1); }},
    {6507, [](ScriptRun& s) {
        const int* const n = s.numbers(4);
        theClient().worlds.sort(n[0], n[1] == 1, n[2], n[3] == 1);
    }},
};

} // namespace

void addSettingInstructions(ScriptInstructions& to) {
    to.add(SETTING);
    to.add(WINDOW);
    to.add(LOGIN);
}

} // namespace rt4
