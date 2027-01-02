#include "client/Client.h"

#include <algorithm>
#include <cstdio>
#include <ctime>

#include "audio/AudioChannel.h"
#include "audio/MidiPcmStream.h"
#include "audio/MidiPlayer.h"
#include "audio/MixerPcmStream.h"
#include "audio/MusicPlayer.h"
#include "audio/SoundPlayer.h"
#include "cache/Js5.h"
#include "cache/Js5NetQueue.h"
#include "client/Archives.h"
#include "client/Caches.h"
#include "client/GameLoop.h"
#include "client/Loading.h"
#include "config/GlobalConfig.h"
#include "config/GlobalJsonConfig.h"
#include "config/Inv.h"
#include "config/PlayerSkillXpTable.h"
#include "config/Preferences.h"
#include "config/VarcDomain.h"
#include "config/VarpDomain.h"
#include "core/ErrorLog.h"
#include "core/Errors.h"
#include "core/LocalizedText.h"
#include "core/Workspace.h"
#include "core/MonotonicClock.h"
#include "core/Options.h"
#include "core/Packet.h"
#include "gamepad/PadFocus.h"
#include "gamepad/PadSettings.h"
#include "graphics/Atmosphere.h"
#include "graphics/Flames.h"
#include "graphics/Font.h"
#include "graphics/Fonts.h"
#include "graphics/ChipPainter.h"
#include "graphics/FrameBuffer.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlModel.h"
#include "graphics/GlRenderer.h"
#include "graphics/Rasteriser.h"
#include "graphics/SoftwareRaster.h"
#include "graphics/Sprites.h"
#include "graphics/Textures.h"
#include "net/ClientProt.h"
#include "net/Connection.h"
#include "net/CreateManager.h"
#include "net/LoginManager.h"
#include "net/Protocol.h"
#include "net/ReflectionCheck.h"
#include "net/ServerList.h"
#include "platform/MidiOutput.h"
#include "platform/Platform.h"
#include "platform/Smaa.h"
#include "ui/Chat.h"
#include "ui/Cheat.h"
#include "ui/ClanChat.h"
#include "ui/Component.h"
#include "ui/DelayedStateChange.h"
#include "ui/DisplayMode.h"
#include "ui/Dragging.h"
#include "ui/FriendsList.h"
#include "ui/FullScreen.h"
#include "ui/GameView.h"
#include "ui/InterfaceInput.h"
#include "ui/InterfaceLayout.h"
#include "ui/InterfaceList.h"
#include "ui/Keyboard.h"
#include "ui/LoadingBar.h"
#include "ui/MiniMap.h"
#include "ui/MiniMapPicture.h"
#include "ui/MiniMenu.h"
#include "ui/Mouse.h"
#include "ui/MouseRecorder.h"
#include "ui/PortMenu.h"
#include "client/MemoryMeter.h"
#include "config/ConsoleProfile.h"
#include "platform/Overlay.h"
#include "platform/Text.h"
#include "ui/MapLoadingScreen.h"
#include "ui/ScreenAreas.h"
#include "ui/Selection.h"
#include "ui/SmaaMenu.h"
#include "ui/StartupBar.h"
#include "ui/StockMarketManager.h"
#include "ui/TitleScreen.h"
#include "ui/WorldMap.h"
#include "ui/WorldMapTiles.h"
#include "graphics/GlTile.h"
#include "graphics/SoftwareSprite.h"
#include "script/ClientScript.h"
#include "audio/SoundBank.h"
#include "audio/VorbisSetup.h"
#include "audio/Song.h"
#include "world/Tile.h"
#include "world/Camera.h"
#include "world/CollisionMap.h"
#include "world/Effects.h"
#include "world/Environment.h"
#include "world/GroundItems.h"
#include "world/Lights.h"
#include "world/LocChanges.h"
#include "world/MapLoader.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/PathFinder.h"
#include "world/Player.h"
#include "world/PlayerAppearance.h"
#include "world/PlayerList.h"
#include "world/Roofs.h"
#include "world/SceneGraph.h"
#include "world/ShadowMap.h"
#include "world/TilePick.h"
#include "world/Equipment.h"
#include "world/SceneRenderer.h"
#include "ui/Cross.h"
#include "ui/HeldItem.h"
#include "ui/MapList.h"
#include "ui/IgnoreList.h"
#include "ui/MouseCursor.h"
#include "ui/PortMenuPages.h"
#include "net/WorldList.h"
#include "script/ClientScriptList.h"
#include "config/BasTypeList.h"
#include "config/CursorTypeList.h"
#include "config/EnumTypeList.h"
#include "config/FloTypeList.h"
#include "config/FluTypeList.h"
#include "config/IdkTypeList.h"
#include "config/InvTypeList.h"
#include "config/LightTypeList.h"
#include "config/LocTypeList.h"
#include "config/MsiTypeList.h"
#include "config/NpcTypeList.h"
#include "config/ObjTypeList.h"
#include "config/ParamTypeList.h"
#include "config/QuickChatCatTypeList.h"
#include "config/QuickChatPhraseTypeList.h"
#include "config/SeqTypeList.h"
#include "config/SpotAnimTypeList.h"
#include "config/StructTypeList.h"
#include "config/VarbitTypeList.h"
#include "config/VarpTypeList.h"
#include "config/HitBarList.h"
#include "graphics/GlRaster.h"
#include "graphics/Material.h"
#include "graphics/FontMetricsList.h"
#include "config/BasType.h"
#include "config/CursorType.h"
#include "config/EnumType.h"
#include "config/FloType.h"
#include "config/FluType.h"
#include "config/IdkType.h"
#include "config/InvType.h"
#include "config/LightType.h"
#include "config/LocType.h"
#include "config/MsiType.h"
#include "config/NpcType.h"
#include "config/ObjType.h"
#include "config/ParamType.h"
#include "config/QuickChatCatType.h"
#include "config/QuickChatPhraseType.h"
#include "config/SeqType.h"
#include "config/SpotAnimType.h"
#include "config/StructType.h"
#include "config/VarbitType.h"
#include "config/VarpType.h"
#include "graphics/SoftwareFont.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "graphics/Sprite.h"
#include "graphics/IndexedSprite.h"
#include "world/User.h"
#include "ui/ComponentAssets.h"
#include "graphics/ModelPicks.h"
#include "graphics/PartPoser.h"
#include "graphics/GlBuffer.h"
#include "graphics/GlSprite.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "core/HuffmanCodec.h"
#include "gamepad/PadControls.h"
#include "gamepad/PadKeys.h"
#include "ui/CameraKeys.h"
#include "gamepad/PadQueue.h"
#include "gamepad/PadSky.h"
#include "gamepad/PadTargets.h"
#include "gamepad/PadWalk.h"
#include "gamepad/PadWheel.h"
#include "graphics/TextureDetail.h"
#include "ui/Find.h"
#include "ui/InterfaceDrawing.h"
#include "world/HintArrows.h"
#include "world/Occlusion.h"
#include "world/SmoothMotion.h"
#include "world/Crowd.h"
#include "world/NpcLimit.h"
#include "world/PlayerLimit.h"
#include "world/PlayerSight.h"
#include "world/CharacterShadow.h"
#include "world/LocModels.h"
#include "world/NearModels.h"
#include "graphics/SimpleModels.h"
#include "cache/MediaFiles.h"
#include "ui/WelcomeScreen.h"
#include "cache/FileOnDisk.h"
#include "cache/UserFolder.h"
#include "graphics/Materials.h"
#include "audio/AreaSoundManager.h"
#include "net/PublicServer.h"
#include "graphics/GlModelArrays.h"
#include "graphics/SoftwareModel.h"
#include "graphics/Texture.h"
#include "script/ScriptRun.h"

namespace rt4 {


struct Client::Parts {
    // The last to go: others give back to them what they have of the graphics card.
    GlCleaner glCleaner;
    GlModelMemory glModelMemory;

    Camera camera;
    PlayerList players;
    NpcList npcs;
    SceneGraph scene;
    PathFinder pathFinder;
    MapLoader mapLoader;
    Lights lights;
    TilePick tilePick;
    Roofs roofs;
    LocChanges locChanges;
    Effects effects;
    Equipment equipment;
    SceneRenderer sceneRenderer;
    InterfaceList interfaces;
    MiniMenu miniMenu;
    Selection selection;
    Mouse mouse;
    GameView gameView;
    WorldMap worldMap;
    Keyboard keyboard;
    Chat chat;
    InterfaceInput interfaceInput;
    ScreenAreas screenAreas;
    ClanChat clanChat;
    FriendsList friendsList;
    MiniMap miniMap;
    DisplayMode displayMode;
    Dragging dragging;
    Cheat cheats;
    Cross cross;
    HeldItem heldItem;
    MapList maps;
    SmaaMenu smaaMenu;
    IgnoreList ignoreList;
    MiniMapPicture miniMapPicture;
    StockMarketManager stockMarket;
    MouseCursor mouseCursor;
    MouseRecorder mouseRecorder;
    PortMenuPages portMenuPages;
    Protocol protocol;
    LoginManager login;
    WorldList worlds;
    CreateManager accountCreation;
    ReflectionCheck reflectionCheck;
    ClientScriptList scripts;
    Archives archives;
    GameLoop gameLoop;
    Loading loading;
    MidiPlayer midiPlayer;
    MusicPlayer musicPlayer;
    BasTypeList basTypes;
    CursorTypeList cursorTypes;
    EnumTypeList enumTypes;
    FloTypeList floTypes;
    FluTypeList fluTypes;
    IdkTypeList idkTypes;
    InvTypeList invTypes;
    LightTypeList lightTypes;
    LocTypeList locTypes;
    MsiTypeList msiTypes;
    NpcTypeList npcTypes;
    ObjTypeList objTypes;
    ParamTypeList paramTypes;
    QuickChatCatTypeList quickChatCategories;
    QuickChatPhraseTypeList quickChatPhrases;
    SeqTypeList seqTypes;
    SpotAnimTypeList spotAnimTypes;
    StructTypeList structTypes;
    VarbitTypeList varbitTypes;
    VarpTypeList varpTypes;
    Preferences preferences;
    VarpDomain varps;
    VarcDomain varcs;
    Inv inventories;
    PlayerSkillXpTable skills;
    HitBarList healthBars;
    GlobalConfig config;
    GlRenderer gl;
    Rasteriser rasteriser;
    SoftwareRaster raster;
    GlRaster glRaster;
    Fonts fonts;
    Sprites sprites;
    Atmosphere atmosphere;
    MaterialState materialState;
    FontMetricsList fontMetrics;
    User user;
    ComponentAssets componentAssets;
    ModelPicks picks;
    ModelPivot pivot;
    PartPoser partPoser;
    GlModelCopies glModelCopies;
    PadControls padControls;
    PadFocus padFocus;
    PadKeys padKeys;
    CameraKeys cameraKeys;
    PadQueue padQueue;
    PadSettings padSettings;
    PadSky padSky;
    MapLoadingScreen mapLoadingScreen;
    PadTargets padTargets;
    PadWalk padWalk;
    PadWheel padWheel;
    Flames flames;
    TextureDetail textureDetail;
    ServerList servers;
    DelayedStateChange stateChanges;
    Find find;
    FullScreen fullScreen;
    InterfaceDrawing interfaceDrawing;
    MemoryMeter memoryMeter;
    PortMenu portMenu;
    TitleScreen titleScreen;
    GroundItems groundItems;
    HintArrows hintArrows;
    ShadowMap shadowMap;
    Occlusion occlusion;
    SmoothMotion smoothMotion;
    Crowd crowd;
    NpcLimit npcLimit;
    PlayerLimit playerLimit;
    PlayerSight playerSight;
    CharacterShadow characterShadow;
    LocModels locModels;
    NearModels nearModels;
    MediaFiles mediaFiles;
    SimpleModels simpleModels;
    WelcomeScreen welcomeScreen;
    Materials materials;
    AreaSoundManager areaSounds;
    SoundPlayer soundPlayer;
    PublicServer publicServer;
    GlModelWork glModelWork;
    SoftwareModelWork softwareModelWork;
    PlayerModels playerModels;
    ScriptStacks scriptStacks;

    explicit Parts(Client& client)
        : camera(client),
          players(client),
          npcs(client),
          scene(client),
          pathFinder(client),
          mapLoader(client),
          lights(client),
          tilePick(client),
          roofs(client),
          locChanges(client),
          effects(client),
          equipment(client),
          sceneRenderer(client),
          interfaces(client),
          miniMenu(client),
          selection(client),
          gameView(client),
          worldMap(client),
          chat(client),
          interfaceInput(client),
          screenAreas(client),
          clanChat(client),
          friendsList(client),
          miniMap(client),
          displayMode(client),
          dragging(client),
          cheats(client),
          cross(client),
          heldItem(client),
          maps(client),
          smaaMenu(client),
          ignoreList(client),
          miniMapPicture(client),
          mouseCursor(client),
          mouseRecorder(client),
          portMenuPages(client),
          protocol(client),
          login(client),
          worlds(client),
          accountCreation(client),
          scripts(client),
          archives(client),
          gameLoop(client),
          loading(client),
          midiPlayer(client),
          musicPlayer(client),
          locTypes(client),
          preferences(client),
          varps(client),
          inventories(client),
          gl(client),
          rasteriser(client),
          raster(client),
          glRaster(client),
          fonts(client),
          sprites(client),
          atmosphere(client),
          fontMetrics(client),
          user(client),
          glModelCopies(client),
          padControls(client),
          padFocus(client),
          padKeys(client),
          cameraKeys(client),
          padQueue(client),
          padSettings(client),
          padSky(client),
          mapLoadingScreen(client),
          padTargets(client),
          padWalk(client),
          padWheel(client),
          flames(client),
          textureDetail(client),
          servers(client),
          stateChanges(client),
          find(client),
          interfaceDrawing(client),
          memoryMeter(client),
          portMenu(client),
          titleScreen(client),
          groundItems(client),
          hintArrows(client),
          shadowMap(client),
          occlusion(client),
          smoothMotion(client),
          crowd(client),
          npcLimit(client),
          playerLimit(client),
          playerSight(client),
          characterShadow(client),
          locModels(client),
          nearModels(client),
          welcomeScreen(client),
          materials(client),
          areaSounds(client),
          soundPlayer(client) {}
};

Client::Client()
    : GameShell(*this)
    , parts_(new Parts(*this))
    , camera(parts_->camera)
    , players(parts_->players)
    , npcs(parts_->npcs)
    , scene(parts_->scene)
    , pathFinder(parts_->pathFinder)
    , mapLoader(parts_->mapLoader)
    , lights(parts_->lights)
    , tilePick(parts_->tilePick)
    , roofs(parts_->roofs)
    , locChanges(parts_->locChanges)
    , effects(parts_->effects)
    , equipment(parts_->equipment)
    , sceneRenderer(parts_->sceneRenderer)
    , interfaces(parts_->interfaces)
    , miniMenu(parts_->miniMenu)
    , selection(parts_->selection)
    , mouse(parts_->mouse)
    , gameView(parts_->gameView)
    , worldMap(parts_->worldMap)
    , keyboard(parts_->keyboard)
    , chat(parts_->chat)
    , interfaceInput(parts_->interfaceInput)
    , screenAreas(parts_->screenAreas)
    , clanChat(parts_->clanChat)
    , friendsList(parts_->friendsList)
    , miniMap(parts_->miniMap)
    , displayMode(parts_->displayMode)
    , dragging(parts_->dragging)
    , cheats(parts_->cheats)
    , cross(parts_->cross)
    , heldItem(parts_->heldItem)
    , maps(parts_->maps)
    , smaaMenu(parts_->smaaMenu)
    , ignoreList(parts_->ignoreList)
    , miniMapPicture(parts_->miniMapPicture)
    , stockMarket(parts_->stockMarket)
    , mouseCursor(parts_->mouseCursor)
    , mouseRecorder(parts_->mouseRecorder)
    , portMenuPages(parts_->portMenuPages)
    , protocol(parts_->protocol)
    , login(parts_->login)
    , worlds(parts_->worlds)
    , accountCreation(parts_->accountCreation)
    , reflectionCheck(parts_->reflectionCheck)
    , scripts(parts_->scripts)
    , archives(parts_->archives)
    , gameLoop(parts_->gameLoop)
    , loading(parts_->loading)
    , midiPlayer(parts_->midiPlayer)
    , musicPlayer(parts_->musicPlayer)
    , basTypes(parts_->basTypes)
    , cursorTypes(parts_->cursorTypes)
    , enumTypes(parts_->enumTypes)
    , floTypes(parts_->floTypes)
    , fluTypes(parts_->fluTypes)
    , idkTypes(parts_->idkTypes)
    , invTypes(parts_->invTypes)
    , lightTypes(parts_->lightTypes)
    , locTypes(parts_->locTypes)
    , msiTypes(parts_->msiTypes)
    , npcTypes(parts_->npcTypes)
    , objTypes(parts_->objTypes)
    , paramTypes(parts_->paramTypes)
    , quickChatCategories(parts_->quickChatCategories)
    , quickChatPhrases(parts_->quickChatPhrases)
    , seqTypes(parts_->seqTypes)
    , spotAnimTypes(parts_->spotAnimTypes)
    , structTypes(parts_->structTypes)
    , varbitTypes(parts_->varbitTypes)
    , varpTypes(parts_->varpTypes)
    , preferences(parts_->preferences)
    , varps(parts_->varps)
    , varcs(parts_->varcs)
    , inventories(parts_->inventories)
    , skills(parts_->skills)
    , healthBars(parts_->healthBars)
    , config(parts_->config)
    , gl(parts_->gl)
    , rasteriser(parts_->rasteriser)
    , raster(parts_->raster)
    , glRaster(parts_->glRaster)
    , fonts(parts_->fonts)
    , sprites(parts_->sprites)
    , atmosphere(parts_->atmosphere)
    , glCleaner(parts_->glCleaner)
    , materialState(parts_->materialState)
    , fontMetrics(parts_->fontMetrics)
    , user(parts_->user)
    , componentAssets(parts_->componentAssets)
    , picks(parts_->picks)
    , pivot(parts_->pivot)
    , partPoser(parts_->partPoser)
    , glModelCopies(parts_->glModelCopies)
    , padControls(parts_->padControls)
    , padFocus(parts_->padFocus)
    , padKeys(parts_->padKeys)
    , cameraKeys(parts_->cameraKeys)
    , padQueue(parts_->padQueue)
    , padSettings(parts_->padSettings)
    , padSky(parts_->padSky)
    , mapLoadingScreen(parts_->mapLoadingScreen)
    , padTargets(parts_->padTargets)
    , padWalk(parts_->padWalk)
    , padWheel(parts_->padWheel)
    , flames(parts_->flames)
    , textureDetail(parts_->textureDetail)
    , servers(parts_->servers)
    , stateChanges(parts_->stateChanges)
    , find(parts_->find)
    , fullScreen(parts_->fullScreen)
    , interfaceDrawing(parts_->interfaceDrawing)
    , memoryMeter(parts_->memoryMeter)
    , portMenu(parts_->portMenu)
    , titleScreen(parts_->titleScreen)
    , groundItems(parts_->groundItems)
    , hintArrows(parts_->hintArrows)
    , shadowMap(parts_->shadowMap)
    , occlusion(parts_->occlusion)
    , smoothMotion(parts_->smoothMotion)
    , crowd(parts_->crowd)
    , npcLimit(parts_->npcLimit)
    , playerLimit(parts_->playerLimit)
    , playerSight(parts_->playerSight)
    , characterShadow(parts_->characterShadow)
    , locModels(parts_->locModels)
    , nearModels(parts_->nearModels)
    , mediaFiles(parts_->mediaFiles)
    , simpleModels(parts_->simpleModels)
    , welcomeScreen(parts_->welcomeScreen)
    , materials(parts_->materials)
    , areaSounds(parts_->areaSounds)
    , soundPlayer(parts_->soundPlayer)
    , publicServer(parts_->publicServer)
    , glModelWork(parts_->glModelWork)
    , glModelMemory(parts_->glModelMemory)
    , softwareModelWork(parts_->softwareModelWork)
    , playerModels(parts_->playerModels)
    , scriptStacks(parts_->scriptStacks)
{
    LocalizedText::setLanguage(0);
    scene.pickTint();
    WorldMapTiles::pickTint(*this);
}

// Its parts can still use it, and each other, while they go.
Client::~Client() {
    parts_.reset();
}

namespace {


const char* const HELP =
    "Usage: rt4 [-Dname=value ...] [--config <path>] [--help] [worldListId modeWhat language game]\n"
    "Custom Options:\n"
    "  --config <path>  Path to the configuration file.\n"
    "  --help               Display this help message.\n"
    "\n"
    "Default Arguments:\n"
    "  worldListId: Identifier for the world list, usually an integer.\n"
    "  modeWhat: Operational mode, where 'live' is normal operation, 'rc' for release candidate, and 'wip' for work-in-progress.\n"
    "  language: Language setting, like 'english' or 'german'.\n"
    "  game: Game version identifier, e.g., 'game0' or 'game1'.\n"
    "\n"
    "These arguments are kept for authentic purposes, reflecting original application parameters.";

void configure(Client& client, const std::vector<std::string>& arguments) {
    std::string path = GlobalConfig::EXTENDED_CONFIG_PATH;
    for (size_t i = 0; i < arguments.size(); i++) {
        if (arguments[i] == "--config" && i + 1 < arguments.size()) {
            path = arguments[++i];
        } else if (arguments[i] == "--help") {
            printLine(HELP);
            platform::exit(0);
        }
    }
    printLine("Loading config path " + path);
    GlobalJsonConfig::load(client, path);
    // This port's own: "smaa" in config.json, or -Drt4.smaa=<preset> over it.
    std::string smaa = options::get("rt4.smaa");
    if (smaa.empty() && client.jsonConfig != nullptr) smaa = client.jsonConfig->smaa;
    platform::Smaa::Preset preset = platform::Smaa::OFF;
    if (!smaa.empty() && !platform::Smaa::parse(smaa, preset)) std::fprintf(stderr, "smaa: expected off, low, medium, high or ultra, not %s\n", smaa.c_str());
    platform::Smaa::setPreset(preset);  // until Preferences.read finds a saved choice
    client.smaaMenu.enabled = true;
}

// The place of an argument's value among those it can have; leaves the program if it isn't there.
int choice(const std::string& value, const char* name, const std::vector<std::string>& values) {
    const auto found = std::find(values.begin(), values.end(), value);
    if (found != values.end()) return (int)(found - values.begin());
    printLine(std::string("Bad ") + name + ", Usage: worldid, <live/rc/wip>, <english/german>, <game0/game1>");
    platform::exit(1);
}

bool isTitle(Client::State state) { return state == Client::LOADING || state == Client::TITLE || state == Client::LOADING_TITLE_MAP; }

void updateTitle(Client& client) {
    client.interfaceInput.begin();
    client.gameLoop.undrawnCycles++;
    client.interfaceInput.update();
    if (!TitleScreen::hasScene(client)) {
        client.flames.update();
    } else {
        client.npcs.updateLoginScreen();
        if (client.login.step == 0 && client.accountCreation.step == 0) {
            client.camera.updateForLogin();
            const int x = client.camera.view.x >> 7, y = client.camera.view.y >> 7;
            if (x < 14 || x >= 90 || y < 14 || y >= 90) client.mapLoader.loadLoginScreen();
        }
    }
    client.interfaceInput.runScripts();
    if (client.titleScreen.isWaiting()) {  // not in the original. A keyboard and a mouse have no such button
        if (client.keyboard.nextKey() || client.mouse.clickButton != 0) client.titleScreen.begin();
        return;
    }
    if (ConsoleProfile::hasLoginScene() && client.fitToInterface()) InterfaceLayout::fitAll(client, true);
    client.dragging.update();
    client.accountCreation.loop();
    client.login.loopAuto();
    client.login.loop();
}

void updateReconnecting(Client& client) {
    client.login.loop();
    const int reply = client.login.reply;
    if (reply == 15) client.login.reconnect();
    else if (reply != -3 && reply != 2) client.login.processLogout();
}

void seedTooltips(Client& client) {
    const std::time_t now = std::time(nullptr);
    const std::tm at = *std::localtime(&now);
    client.miniMenu.tooltipSeed = at.tm_hour * 600 + at.tm_min * 10 + at.tm_sec / 6;
    client.miniMenu.random.setSeed((int64_t)client.miniMenu.tooltipSeed);
}

// The canvas after a change of the window, once that is over
void followWindow(Client& client) {
    const bool isShown = client.state == Client::PLAYING || client.state == Client::TITLE;
    const bool isDue = client.displayMode.canvasReplaceTime != 0 && client.displayMode.canvasReplaceTime < MonotonicClock::currentTimeMillis();
    if (isShown && (client.replaceCanvas || isDue))
        client.displayMode.setWindowMode(client.replaceCanvas, client.displayMode.rendererMode(), client.preferences.fullScreenWidth, client.preferences.fullScreenHeight);
    if (client.fullScreenWindow == nullptr) {
        const platform::Window::Size size = client.mainWindow->size();
        if (size.width == client.frameWidth && size.height == client.frameHeight) return;
        client.updateCanvasSize();
        client.displayMode.canvasReplaceTime = MonotonicClock::currentTimeMillis() + 500;
    } else if (!client.focus && isShown) {
        client.displayMode.setWindowMode(false, client.preferences.windowMode, -1, -1);
    }
}

// The console's graphics chip, if there is one and it draws this: then always all of the picture. Not in the original
ChipPainter* painterNow(Client& client) {
    const bool isDrawn = client.state == Client::TITLE || (client.state == Client::PLAYING && client.displayMode.hasHdView());
    return isDrawn && !client.gl.enabled ? client.raster.screenPainter : nullptr;
}

template <typename Draw>
void withPainter(Client& client, bool isFlat, const Draw& draw) {
    ChipPainter* const painter = painterNow(client);
    if (painter != nullptr) painter->begin(client.raster.width, client.raster.height, isFlat);
    client.raster.paintWith(painter);
    draw();
    client.raster.paintWith(nullptr);
    if (painter != nullptr) painter->end();
}

void draw(Client& client, bool isEverything) {
    switch (client.state) {
        case Client::STARTING:
            if (ConsoleProfile::isOn()) client.mapLoadingScreen.drawStart(isEverything);
            else StartupBar::draw(client, isEverything, LocalizedText::of(Phrase::GAME0_LOADING), client.loading.text, client.loading.percentage);
            break;
        case Client::LOADING: LoadingBar::render(client, false, client.fonts.b12Full); break;
        case Client::TITLE: withPainter(client, !TitleScreen::hasScene(client) || client.titleScreen.hasWideForm(), [&] { client.titleScreen.draw(); }); break;
        case Client::LOADING_MAP:
        case Client::LOADING_TITLE_MAP: {
            if (client.mapLoadingScreen.isUsed()) {
                client.mapLoadingScreen.draw();
                break;
            }
            const int percent = client.mapLoader.getPercent();
            client.fonts.drawTextOnScreen(false, percent == -1 ? LocalizedText::of(Phrase::LOADING) : LocalizedText::of(Phrase::LOADING) + "<br>(" + Text::number(percent) + "%)");
            break;
        }
        case Client::PLAYING: withPainter(client, false, [&] { client.gameLoop.draw(); }); break;
        case Client::RECONNECTING: client.fonts.drawTextOnScreen(false, LocalizedText::of(Phrase::CONLOST) + "<br>" + LocalizedText::of(Phrase::ATTEMPT_TO_REESTABLISH)); break;
        case Client::FAILED: break;
    }
}

// Puts what was drawn into the window
void show(Client& client, bool isEverything) {
    if (client.gl.enabled) {
        client.gl.swapBuffers();
        client.screenAreas.showAll();
    } else if ((client.state == Client::PLAYING || client.state == Client::TITLE) && client.cheats.rectDebug == 0 && !isEverything && !client.displayMode.hasHdView() && painterNow(client) == nullptr) {
        for (int i = 0; i < client.screenAreas.count; i++) {
            ScreenAreas::Area& area = client.screenAreas.all[i];
            if (area.isChanged) client.raster.frameBuffer->show(area.x, area.y, area.width, area.height);
            area.isChanged = false;
        }
    } else {
        client.raster.frameBuffer->show();
        client.screenAreas.showAll();
    }
}

} // namespace

// ---- the start ---------------------------------------------------------------------------------

void Client::start(std::vector<std::string> arguments) {
    try {
        configure(*this, arguments);
    } catch (const Error& error) {
        reportError(error);
    }
    try {
        if (arguments.size() != 4) arguments = {"1", "live", "english", "game0"};
        worldListId = Text(arguments[0]).toNumber();
        if (jsonConfig != nullptr) worldListId = jsonConfig->world;
        modeWhere = 2;
        modeWhat = choice(arguments[1], "modewhat", {"live", "rc", "wip"});
        const int code = LocalizedText::languageId(Text(arguments[2]));
        language = code != -1 ? code : choice(arguments[2], "language", {"english", "german"});
        LocalizedText::setLanguage(language);
        game = choice(arguments[3], "game", {"game0", "game1"});
        settings = "";
        startApplication();
    } catch (const Error& error) {
        reportError(error);
    }
}

void Client::mainInit() {
    updateCanvasSize();
    preferences.read();
    cameraKeys.read();
    if (ConsoleProfile::isOn()) {
        cheats.displayFps = true;  // and the memory
        ConsoleProfile::load();
        useConsolePicture();
        updateCanvasSize();
    }
    portMenu.applySaved();  // not in the original
    padSettings.load();
    servers.apply();

    const Borrowed<GlobalJsonConfig> config = jsonConfig;
    const std::string host = config != nullptr ? config->ip_address : GlobalConfig::DEFAULT_HOSTNAME;
    const int port = config != nullptr ? config->server_port : GlobalConfig::DEFAULT_PORT + worldListId;
    const int alternatePort = (config != nullptr ? config->server_port : GlobalConfig::ALTERNATE_PORT) + worldListId;
    gameServer = worldListServer = {host, port, port, alternatePort};
    user.worldId = worldListId;

    if (game == 1) {
        cheats.shiftClick = true;
        atmosphere.ordinary.lightColor = 0xFFFFFF;
        atmosphere.ordinary.fogColor = 0;
    }
    playerModels.useColorsOf(game);
    archives.openFiles(modeWhat + 32);
    if (ConsoleProfile::isOn()) {
        mediaFiles.open([&](const char* name, int64_t most) { return UserFolder::openCacheFile(modeWhat + 32, "runescape", name, most); });
        mediaFiles.places.hasRoom = [this](int bytes) { return memoryMeter.hasRoomToKeep(bytes); };
        mediaFiles.keepMoreIf([this](int bytes) { return state != LOADING_MAP && state != LOADING_TITLE_MAP && memoryMeter.hasRoomToKeep(bytes); });
        mediaFiles.places.open([&](const char* name, int64_t most) { return UserFolder::openCacheFile(modeWhat + 32, "runescape", name, most); });
        simpleModels.isOn = true;
        if (ConsoleProfile::isSd()) Workspace::reserve(2120 * 1024);  // the largest pack of a place has 2113 KB
    }
}

// ---- what it is doing --------------------------------------------------------------------------

void Client::setState(State next) {
    if (state == next) return;
    if (next == RECONNECTING) {
        login.clear();
    } else if (protocol.previousSocket != nullptr) {
        protocol.previousSocket->close();
        protocol.previousSocket = nullptr;
    }
    if (next == LOADING_MAP || next == LOADING_TITLE_MAP) {
        mapLoader.begin();
        mapLoadingScreen.begin();
        worldMap.clear(true);
    }
    if (state == LOADING) mapLoadingScreen.endStart();
    if (next == LOADING) titleScreen.load(archives.all[Archives::SPRITES]);
    else titleScreen.clear();
    if (isTitle(state) != isTitle(next)) {
        padFocus.leave();  // or it would go to what is nearest to where it was
        if (isTitle(next)) {
            musicPlayer.groupId = musicPlayer.titleSong;
            if (preferences.musicVolume == 0) midiPlayer.fadeOut();
            else midiPlayer.fadeTo(archives.all[Archives::MUSIC], musicPlayer.titleSong, preferences.musicVolume);
        } else {
            midiPlayer.fadeOut();
            if (ConsoleProfile::isOn()) flames.unload();
        }
        archives.netQueue->writeLoggedIn(!isTitle(next));
    }
    if (gl.enabled && (next == LOADING_MAP || next == LOADING_TITLE_MAP || next == RECONNECTING)) gl.copyFrontToBack();
    state = next;
}

void Client::fail(const std::string& name) {
    error(name);
    state = FAILED;
}

void Client::startSession() {
    gameLoop.reset();
    focus = true;
    mouse.prevClickTime = 0;
    mouse.idleLoops = 0;
    mouseRecorder.reset();

    protocol.opcode = protocol.opcode2 = protocol.opcode3 = protocol.opcode4 = -1;
    protocol.logoutTimer = 0;
    protocol.verifyId = 0;
    protocol.outboundBuffer.offset = 0;
    protocol.inboundBuffer.offset = 0;
    login.ticksSinceLastPacket = 0;
    reflectionCheck.all.clear();
    user.rebootTimer = 0;

    std::fill(players.players.begin(), players.players.end(), nullptr);
    std::fill(players.appearanceCache.begin(), players.appearanceCache.end(), nullptr);
    players.size = 0;
    players.self = players.players[2047] = makeRef<Player>();
    std::fill(npcs.npcs.begin(), npcs.npcs.end(), nullptr);
    npcs.size = 0;
    effects.clear();
    groundItems.clear();
    locChanges.clear();
    soundPlayer.clear();
    camera.reset();  // and the map
    miniMap.arrows.fill(HintArrow());
    roofs.neverRemove = false;
    if (gl.enabled) atmosphere.finishFade();

    std::fill(chat.messages.begin(), chat.messages.end(), nullptr);
    chat.size = 0;
    friendsList.state = 0;
    friendsList.all.clear();
    clanChat.clear();
    for (Owned<StockMarketOffer>& offer : stockMarket.offers) offer = makeOwned<StockMarketOffer>();
    inventories.clear();
    varps.reset();
    stateChanges.clear();
    std::fill(varcs.varcs.begin(), varcs.varcs.end(), -1);
    for (int i = 0; i < 25; i++) skills.boostedLevels.at(i) = skills.baseLevels.at(i) = skills.experience.at(i) = 0;
    user.defaultAppearance->set(*this, PlayerAppearance::Colors{{}}, -1, false, PlayerAppearance::usualParts(*this, false), -1);
    for (int i = 0; i < 8; i++) {
        user.options.at(i) = nullptr;
        user.secondaryOptions.at(i) = false;
        user.cursors.at(i) = -1;
    }

    selection.clear();
    interfaces.closeAll();
    interfaces.waitingComponent = nullptr;
    miniMenu.isOpen = false;
    miniMenu.truncate(0);
    miniMenu.walkText = LocalizedText::of(Phrase::WALKHERE);
    miniMenu.clearSprites();
    miniMenu.isStyled = false;
    recolorPalette = UniqueArray<int16_t>(256);
    gameView.isLoading = true;
    screenAreas.redrawAll();
    ClientProt::sendWindowDetails(*this);
}

void Client::clearScene() {
    scene.clear();
    for (const Owned<CollisionMap>& map : pathFinder.collisionMaps) map->clear();
}

void Client::reloadForRenderer() {
    scene.clear();
    miniMapPicture.clear();
    Caches::clear(*this);
    rasteriser.textures->clear();
    lights.clear();
    GlModel::resetCopyTargets(*this);
    shadowMap.destroy();
    this->sprites.clear();
    worldMap.clear(false);
    titleScreen.clear();
    for (const Ref<Player>& player : players.players) if (player != nullptr) player->attachment.entity = nullptr;
    if (gl.enabled && !ConsoleProfile::isOn()) shadowMap.setup();
    const Borrowed<Js5>& sprites = archives.all[Archives::SPRITES];
    fonts.load(sprites, archives.all[Archives::FONTS]);
    this->sprites.load(sprites);
    miniMenu.clearSprites();
    if (state == LOADING) titleScreen.load(sprites);
    if (state == TITLE) TitleScreen::start(*this);
    if (state == PLAYING) setState(LOADING_MAP);
}

void Client::mainLoop() {
    platform::allowPlayedInput(!servers.isPublic());  // not in the original
    if (state == FAILED) return;
    if (++cycle % 1000 == 1) seedTooltips(*this);
    const char* const problem = archives.update();
    if (problem != nullptr) fail(problem);
    simpleModels.work();  // not in the original
    welcomeScreen.update();
    midiPlayer.update();
    if (state != PLAYING) keyboard.lettersTurn = false;  // (names and passwords)
    keyboard.loop();
    mouse.loop();
    mouse.wheelRotation += padFocus.takeWheel();  // not in the original: the controller's
    if (gl.enabled) glCleaner.process();

    if (state == STARTING || state == LOADING) {
        loading.update();
        resetTimer();
    } else if (state == LOADING_MAP || state == LOADING_TITLE_MAP) {
        mapLoader.update();
    }
    if (state == TITLE) updateTitle(*this);
    else if (state == PLAYING) {
        gameLoop.update();
        if (state == PLAYING && ConsoleProfile::isOn()) mapLoader.readAhead();
    }
    else if (state == RECONNECTING) updateReconnecting(*this);
}

void Client::mainRedraw() {
    memoryMeter.frame();  // not in the original
    if (state == FAILED) return;
    if (midiPlayer.startIfLoaded() && midiPlayer.jingle && musicChannel_ != nullptr) musicChannel_->discardQueued();
    followWindow(*this);
    if (welcomeScreen.keepsPicture()) return;  // not in the original
    if (state == LOADING_TITLE_MAP && !gl.enabled) return;  // nor this: the last picture stays, as with OpenGL
    const bool isEverything = fullRedraw.exchange(false);
    if (isEverything) paintFrameLetterbox();
    if (displayMode.hasHdView() || painterNow(*this) != nullptr) screenAreas.redrawAll();
    draw(*this, isEverything);
    if (state != STARTING) show(*this, isEverything);
    if (loading.isDone) Caches::age(*this);
    if (loading.isDone && ConsoleProfile::isOn()) Caches::keepSmall(*this);
    if (ConsoleProfile::isOn() && (state == TITLE || state == PLAYING) && !platform::Overlay::isOpen()) platform::forgetFonts();
    if (preferences.safeMode && state == TITLE && interfaces.topLevelInterface != -1) {
        preferences.safeMode = false;
        preferences.write();
    }
}

void Client::mainQuit() {
    if (gl.enabled) gl.quit();
    if (fullScreenWindow != nullptr) fullScreen.leave(fullScreenWindow);
    mouseRecorder.stop();
    if (protocol.socket != nullptr) protocol.socket->close();
    protocol.socket = nullptr;
    closeAudio();
    if (musicStream != nullptr) musicStream->setOutput(nullptr);  // or a device could go on with its last notes
    mediaFiles.close();
    archives.close();
}

// ---- sound -------------------------------------------------------------------------------------

void Client::openAudio() {
    AudioChannel::stereo = preferences.stereo;
    musicChannel_ = AudioChannel::open(GlobalConfig::AUDIO_SAMPLE_RATE, musicStream);  // (a second ahead)
    soundChannel_ = AudioChannel::open(2048, soundStream);
}

void Client::closeAudio() {
    if (musicChannel_ != nullptr) musicChannel_->quit();
    if (soundChannel_ != nullptr) soundChannel_->quit();
}

void Client::startAudio() {
    musicStream = makeRef<MidiPcmStream>();
    soundStream = makeRef<MixerPcmStream>();
    openAudio();
}

void Client::reopenAudio() {
    closeAudio();
    openAudio();
}

void Client::ignoreAudioGap() {
    if (soundChannel_ != nullptr) soundChannel_->ignoreGap();
    if (musicChannel_ != nullptr) musicChannel_->ignoreGap();
}

} // namespace rt4
