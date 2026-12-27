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
#include "core/MonotonicClock.h"
#include "core/Options.h"
#include "core/Packet.h"
#include "gamepad/PadFocus.h"
#include "gamepad/PadSettings.h"
#include "graphics/Atmosphere.h"
#include "graphics/Flames.h"
#include "graphics/Font.h"
#include "graphics/Fonts.h"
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
#include "ui/InterfaceList.h"
#include "ui/Keyboard.h"
#include "ui/LoadingBar.h"
#include "ui/MiniMap.h"
#include "ui/MiniMapPicture.h"
#include "ui/MiniMenu.h"
#include "ui/Mouse.h"
#include "ui/MouseRecorder.h"
#include "ui/PortMenu.h"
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
#include "graphics/GlBuffer.h"
#include "graphics/GlSprite.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "core/HuffmanCodec.h"
#include "gamepad/PadControls.h"
#include "gamepad/PadKeys.h"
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
#include "world/CharacterShadow.h"
#include "world/LocModels.h"
#include "graphics/Materials.h"
#include "audio/AreaSoundManager.h"
#include "net/PublicServer.h"
#include "graphics/GlModelArrays.h"
#include "graphics/SoftwareModel.h"
#include "graphics/Texture.h"
#include "script/ScriptRun.h"

namespace rt4 {


Client* Client::instance = nullptr;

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
    GlModelCopies glModelCopies;
    PadControls padControls;
    PadFocus padFocus;
    PadKeys padKeys;
    PadQueue padQueue;
    PadSettings padSettings;
    PadSky padSky;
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
    PortMenu portMenu;
    TitleScreen titleScreen;
    GroundItems groundItems;
    HintArrows hintArrows;
    ShadowMap shadowMap;
    Occlusion occlusion;
    SmoothMotion smoothMotion;
    Crowd crowd;
    CharacterShadow characterShadow;
    LocModels locModels;
    Materials materials;
    AreaSoundManager areaSounds;
    SoundPlayer soundPlayer;
    PublicServer publicServer;
    GlModelWork glModelWork;
    SoftwareModelWork softwareModelWork;
    TextureBrightness textureBrightness;
    PlayerModels playerModels;
    ScriptStacks scriptStacks;
    // @parts@
};

// (With the brackets, what has no value of its own is zero.)
Client::Client()
    : parts_(new Parts())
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
    , glModelCopies(parts_->glModelCopies)
    , padControls(parts_->padControls)
    , padFocus(parts_->padFocus)
    , padKeys(parts_->padKeys)
    , padQueue(parts_->padQueue)
    , padSettings(parts_->padSettings)
    , padSky(parts_->padSky)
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
    , portMenu(parts_->portMenu)
    , titleScreen(parts_->titleScreen)
    , groundItems(parts_->groundItems)
    , hintArrows(parts_->hintArrows)
    , shadowMap(parts_->shadowMap)
    , occlusion(parts_->occlusion)
    , smoothMotion(parts_->smoothMotion)
    , crowd(parts_->crowd)
    , characterShadow(parts_->characterShadow)
    , locModels(parts_->locModels)
    , materials(parts_->materials)
    , areaSounds(parts_->areaSounds)
    , soundPlayer(parts_->soundPlayer)
    , publicServer(parts_->publicServer)
    , glModelWork(parts_->glModelWork)
    , glModelMemory(parts_->glModelMemory)
    , softwareModelWork(parts_->softwareModelWork)
    , textureBrightness(parts_->textureBrightness)
    , playerModels(parts_->playerModels)
    , scriptStacks(parts_->scriptStacks)
      // @refs@
{
    instance = this;
}

// Its parts can still use it, and each other, while they go.
Client::~Client() {
    parts_.reset();
    instance = nullptr;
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

void configure(const std::vector<std::string>& arguments) {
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
    GlobalJsonConfig::load(path);
    // This port's own: "smaa" in config.json, or -Drt4.smaa=<preset> over it.
    std::string smaa = options::get("rt4.smaa");
    if (smaa.empty() && theClient().jsonConfig != nullptr) smaa = theClient().jsonConfig->smaa;
    platform::Smaa::Preset preset = platform::Smaa::OFF;
    if (!smaa.empty() && !platform::Smaa::parse(smaa, preset)) std::fprintf(stderr, "smaa: expected off, low, medium, high or ultra, not %s\n", smaa.c_str());
    platform::Smaa::setPreset(preset);  // until Preferences.read finds a saved choice
    theClient().smaaMenu.enabled = true;
}

// The place of an argument's value among those it can have; leaves the program if it isn't there.
int choice(const std::string& value, const char* name, const std::vector<std::string>& values) {
    const auto found = std::find(values.begin(), values.end(), value);
    if (found != values.end()) return (int)(found - values.begin());
    printLine(std::string("Bad ") + name + ", Usage: worldid, <live/rc/wip>, <english/german>, <game0/game1>");
    platform::exit(1);
}

bool isTitle(Client::State state) { return state == Client::LOADING || state == Client::TITLE || state == Client::LOADING_TITLE_MAP; }

void updateTitle() {
    theClient().interfaceInput.begin();
    theClient().gameLoop.undrawnCycles++;
    theClient().interfaceInput.update();
    if (!theClient().gl.enabled) {
        theClient().flames.update();
    } else {
        theClient().npcs.updateLoginScreen();
        if (theClient().login.step == 0 && theClient().accountCreation.step == 0) {
            theClient().camera.updateForLogin();
            const int x = theClient().camera.view.x >> 7, y = theClient().camera.view.y >> 7;
            if (x < 14 || x >= 90 || y < 14 || y >= 90) theClient().mapLoader.loadLoginScreen();
        }
    }
    theClient().interfaceInput.runScripts();
    theClient().dragging.update();
    theClient().accountCreation.loop();
    theClient().login.loopAuto();
    theClient().login.loop();
}

void updateReconnecting() {
    theClient().login.loop();
    const int reply = theClient().login.reply;
    if (reply == 15) theClient().login.reconnect();
    else if (reply != -3 && reply != 2) theClient().login.processLogout();
}

void seedTooltips() {
    const std::time_t now = std::time(nullptr);
    const std::tm at = *std::localtime(&now);
    theClient().miniMenu.tooltipSeed = at.tm_hour * 600 + at.tm_min * 10 + at.tm_sec / 6;
    theClient().miniMenu.random.setSeed((int64_t)theClient().miniMenu.tooltipSeed);
}

// The canvas after a change of the window, once that is over
void followWindow() {
    const bool isShown = theClient().state == Client::PLAYING || theClient().state == Client::TITLE;
    const bool isDue = theClient().displayMode.canvasReplaceTime != 0 && theClient().displayMode.canvasReplaceTime < MonotonicClock::currentTimeMillis();
    if (isShown && (theClient().replaceCanvas || isDue))
        theClient().displayMode.setWindowMode(theClient().replaceCanvas, theClient().displayMode.getWindowMode(), theClient().preferences.fullScreenWidth, theClient().preferences.fullScreenHeight);
    if (theClient().fullScreenWindow == nullptr) {
        const platform::Window::Size size = theClient().mainWindow->size();
        if (size.width == theClient().frameWidth && size.height == theClient().frameHeight) return;
        theClient().updateCanvasSize();
        theClient().displayMode.canvasReplaceTime = MonotonicClock::currentTimeMillis() + 500;
    } else if (!theClient().focus && isShown) {
        theClient().displayMode.setWindowMode(false, theClient().preferences.windowMode, -1, -1);
    }
}

void draw(bool isEverything) {
    switch (theClient().state) {
        case Client::STARTING: StartupBar::draw(isEverything, LocalizedText::of(Phrase::GAME0_LOADING), theClient().loading.text, theClient().loading.percentage); break;
        case Client::LOADING: LoadingBar::render(false, theClient().fonts.b12Full); break;
        case Client::TITLE: theClient().titleScreen.draw(); break;
        case Client::LOADING_MAP:
        case Client::LOADING_TITLE_MAP: {
            const int percent = theClient().mapLoader.getPercent();
            theClient().fonts.drawTextOnScreen(false, percent == -1 ? LocalizedText::of(Phrase::LOADING) : LocalizedText::of(Phrase::LOADING) + "<br>(" + Text::number(percent) + "%)");
            break;
        }
        case Client::PLAYING: theClient().gameLoop.draw(); break;
        case Client::RECONNECTING: theClient().fonts.drawTextOnScreen(false, LocalizedText::of(Phrase::CONLOST) + "<br>" + LocalizedText::of(Phrase::ATTEMPT_TO_REESTABLISH)); break;
        case Client::FAILED: break;
    }
}

// Puts what was drawn into the window
void show(bool isEverything) {
    if (theClient().gl.enabled) {
        theClient().gl.swapBuffers();
        theClient().screenAreas.showAll();
    } else if ((theClient().state == Client::PLAYING || theClient().state == Client::TITLE) && theClient().cheats.rectDebug == 0 && !isEverything) {
        for (int i = 0; i < theClient().screenAreas.count; i++) {
            ScreenAreas::Area& area = theClient().screenAreas.all[i];
            if (area.isChanged) theClient().raster.frameBuffer->show(area.x, area.y, area.width, area.height);
            area.isChanged = false;
        }
    } else {
        theClient().raster.frameBuffer->show();
        theClient().screenAreas.showAll();
    }
}

} // namespace

// ---- the start ---------------------------------------------------------------------------------

void Client::setUp() {
    static Owned<Client> s_client;
    s_client = nullptr;
    s_client = makeOwned<Client>();
    LocalizedText::setLanguage(0);
    theClient().scene.pickTint();
    WorldMapTiles::pickTint();
}

void Client::start(std::vector<std::string> arguments) {
    try {
        configure(arguments);
    } catch (const Error& error) {
        reportError(error);
    }
    try {
        if (arguments.size() != 4) arguments = {"1", "live", "english", "game0"};
        worldListId = Text(arguments[0]).toNumber();
        if (theClient().jsonConfig != nullptr) worldListId = theClient().jsonConfig->world;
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
    theClient().preferences.read();
    theClient().portMenu.applySaved();  // not in the original
    theClient().padSettings.load();
    theClient().servers.apply();

    const Borrowed<GlobalJsonConfig> config = theClient().jsonConfig;
    const std::string host = config != nullptr ? config->ip_address : GlobalConfig::DEFAULT_HOSTNAME;
    const int port = config != nullptr ? config->server_port : GlobalConfig::DEFAULT_PORT + worldListId;
    const int alternatePort = (config != nullptr ? config->server_port : GlobalConfig::ALTERNATE_PORT) + worldListId;
    gameServer = worldListServer = {host, port, port, alternatePort};
    theClient().user.worldId = worldListId;

    if (game == 1) {
        theClient().cheats.shiftClick = true;
        atmosphere.ordinary.lightColor = 0xFFFFFF;
        atmosphere.ordinary.fogColor = 0;
    }
    theClient().playerModels.useColorsOf(game);
    theClient().archives.openFiles(modeWhat + 32);
}

// ---- what it is doing --------------------------------------------------------------------------

void Client::setState(State next) {
    if (state == next) return;
    if (next == RECONNECTING) {
        theClient().login.clear();
    } else if (theClient().protocol.previousSocket != nullptr) {
        theClient().protocol.previousSocket->close();
        theClient().protocol.previousSocket = nullptr;
    }
    if (next == LOADING_MAP || next == LOADING_TITLE_MAP) {
        theClient().mapLoader.begin();
        theClient().worldMap.clear(true);
    }
    if (next == LOADING) theClient().titleScreen.load(theClient().archives.all[Archives::SPRITES]);
    else theClient().titleScreen.clear();
    if (isTitle(state) != isTitle(next)) {
        if (isTitle(next)) {
            theClient().musicPlayer.groupId = theClient().musicPlayer.titleSong;
            if (theClient().preferences.musicVolume == 0) theClient().midiPlayer.fadeOut();
            else theClient().midiPlayer.fadeTo(theClient().archives.all[Archives::MUSIC], theClient().musicPlayer.titleSong, theClient().preferences.musicVolume);
        } else {
            theClient().midiPlayer.fadeOut();
        }
        theClient().archives.netQueue->writeLoggedIn(!isTitle(next));
    }
    if (theClient().gl.enabled && (next == LOADING_MAP || next == LOADING_TITLE_MAP || next == RECONNECTING)) theClient().gl.copyFrontToBack();
    state = next;
}

void Client::fail(const std::string& name) {
    error(name);
    state = FAILED;
}

void Client::startSession() {
    theClient().gameLoop.reset();
    theClient().focus = true;
    theClient().mouse.prevClickTime = 0;
    theClient().mouse.idleLoops = 0;
    theClient().mouseRecorder.reset();

    theClient().protocol.opcode = theClient().protocol.opcode2 = theClient().protocol.opcode3 = theClient().protocol.opcode4 = -1;
    theClient().protocol.logoutTimer = 0;
    theClient().protocol.verifyId = 0;
    theClient().protocol.outboundBuffer.offset = 0;
    theClient().protocol.inboundBuffer.offset = 0;
    theClient().login.ticksSinceLastPacket = 0;
    theClient().reflectionCheck.all.clear();
    theClient().user.rebootTimer = 0;

    std::fill(theClient().players.players.begin(), theClient().players.players.end(), nullptr);
    std::fill(theClient().players.appearanceCache.begin(), theClient().players.appearanceCache.end(), nullptr);
    theClient().players.size = 0;
    theClient().players.self = theClient().players.players[2047] = makeRef<Player>();
    std::fill(theClient().npcs.npcs.begin(), theClient().npcs.npcs.end(), nullptr);
    theClient().npcs.size = 0;
    theClient().effects.clear();
    theClient().groundItems.clear();
    theClient().locChanges.clear();
    theClient().soundPlayer.clear();
    theClient().camera.reset();  // and the map
    theClient().miniMap.arrows.fill(HintArrow());
    theClient().roofs.neverRemove = false;
    if (theClient().gl.enabled) theClient().atmosphere.finishFade();

    std::fill(theClient().chat.messages.begin(), theClient().chat.messages.end(), nullptr);
    theClient().chat.size = 0;
    theClient().friendsList.state = 0;
    theClient().friendsList.all.clear();
    theClient().clanChat.clear();
    for (Owned<StockMarketOffer>& offer : theClient().stockMarket.offers) offer = makeOwned<StockMarketOffer>();
    theClient().inventories.clear();
    theClient().varps.reset();
    theClient().stateChanges.clear();
    std::fill(theClient().varcs.varcs.begin(), theClient().varcs.varcs.end(), -1);
    for (int i = 0; i < 25; i++) theClient().skills.boostedLevels.at(i) = theClient().skills.baseLevels.at(i) = theClient().skills.experience.at(i) = 0;
    theClient().user.defaultAppearance->set(PlayerAppearance::Colors{{}}, -1, false, PlayerAppearance::usualParts(false), -1);
    for (int i = 0; i < 8; i++) {
        theClient().user.options.at(i) = nullptr;
        theClient().user.secondaryOptions.at(i) = false;
        theClient().user.cursors.at(i) = -1;
    }

    theClient().selection.clear();
    theClient().interfaces.closeAll();
    theClient().interfaces.waitingComponent = nullptr;
    theClient().miniMenu.isOpen = false;
    theClient().miniMenu.truncate(0);
    theClient().miniMenu.walkText = LocalizedText::of(Phrase::WALKHERE);
    theClient().miniMenu.clearSprites();
    theClient().miniMenu.isStyled = false;
    recolorPalette = UniqueArray<int16_t>(256);
    theClient().gameView.isLoading = true;
    theClient().screenAreas.redrawAll();
    ClientProt::sendWindowDetails();
}

void Client::clearScene() {
    theClient().scene.clear();
    for (const Owned<CollisionMap>& map : theClient().pathFinder.collisionMaps) map->clear();
}

void Client::reloadForRenderer() {
    theClient().scene.clear();
    theClient().miniMapPicture.clear();
    Caches::clear();
    theClient().rasteriser.textures->clear();
    theClient().lights.clear();
    GlModel::resetCopyTargets();
    theClient().shadowMap.destroy();
    theClient().sprites.clear();
    theClient().worldMap.clear(false);
    theClient().titleScreen.clear();
    for (const Ref<Player>& player : theClient().players.players) if (player != nullptr) player->attachment.entity = nullptr;
    if (theClient().gl.enabled) theClient().shadowMap.setup();
    const Borrowed<Js5>& sprites = theClient().archives.all[Archives::SPRITES];
    theClient().fonts.load(sprites, theClient().archives.all[Archives::FONTS]);
    theClient().sprites.load(sprites);
    theClient().miniMenu.clearSprites();
    if (state == LOADING) theClient().titleScreen.load(sprites);
    if (state == TITLE) TitleScreen::start();
    if (state == PLAYING) setState(LOADING_MAP);
}

void Client::mainLoop() {
    platform::allowPlayedInput(!theClient().servers.isPublic());  // not in the original
    if (state == FAILED) return;
    if (++cycle % 1000 == 1) seedTooltips();
    const char* const problem = theClient().archives.update();
    if (problem != nullptr) fail(problem);
    theClient().midiPlayer.update();
    theClient().keyboard.loop();
    theClient().mouse.loop();
    theClient().mouse.wheelRotation += theClient().padFocus.takeWheel();  // not in the original: the controller's
    if (theClient().gl.enabled) theClient().glCleaner.process();

    if (state == STARTING || state == LOADING) {
        theClient().loading.update();
        resetTimer();
    } else if (state == LOADING_MAP || state == LOADING_TITLE_MAP) {
        theClient().mapLoader.update();
    }
    if (state == TITLE) updateTitle();
    else if (state == PLAYING) theClient().gameLoop.update();
    else if (state == RECONNECTING) updateReconnecting();
}

void Client::mainRedraw() {
    if (state == FAILED) return;
    if (theClient().midiPlayer.startIfLoaded() && theClient().midiPlayer.jingle && musicChannel_ != nullptr) musicChannel_->discardQueued();
    followWindow();
    const bool isEverything = fullRedraw.exchange(false);
    if (isEverything) paintFrameLetterbox();
    if (theClient().gl.enabled) theClient().screenAreas.redrawAll();
    draw(isEverything);
    if (state != STARTING) show(isEverything);
    if (theClient().loading.isDone) Caches::age();
    if (theClient().preferences.safeMode && state == TITLE && theClient().interfaces.topLevelInterface != -1) {
        theClient().preferences.safeMode = false;
        theClient().preferences.write();
    }
}

void Client::mainQuit() {
    if (theClient().gl.enabled) theClient().gl.quit();
    if (fullScreenWindow != nullptr) theClient().fullScreen.leave(fullScreenWindow);
    theClient().mouseRecorder.stop();
    if (theClient().protocol.socket != nullptr) theClient().protocol.socket->close();
    theClient().protocol.socket = nullptr;
    closeAudio();
    theClient().archives.close();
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
