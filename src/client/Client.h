#ifndef RT4_CLIENT_H
#define RT4_CLIENT_H

#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "client/GameShell.h"
#include "core/Array.h"
#include "core/Owned.h"
#include "core/UniqueArray.h"
#include "core/Text.h"
#include "net/ServerAddress.h"

namespace rt4 {

class AudioChannel;
class ScriptStacks;
class PlayerModels;
class SoftwareModelWork;
class GlModelMemory;
class GlModelWork;
class PublicServer;
class SoundPlayer;
class AreaSoundManager;
class Materials;
class LocModels;
class NearModels;
class SimpleModels;
class MediaFiles;
class WelcomeScreen;
class CharacterShadow;
class Crowd;
class NpcLimit;
class PlayerLimit;
class PlayerSight;
class SmoothMotion;
class Occlusion;
class ShadowMap;
class HintArrows;
class GroundItems;
class TitleScreen;
class MemoryMeter;
class PortMenu;
class InterfaceDrawing;
class FullScreen;
class Find;
class DelayedStateChange;
class ServerList;
class TextureDetail;
class Flames;
class PadWheel;
class PadWalk;
class PadTargets;
class PadSky;
class MapLoadingScreen;
class PadSettings;
class PadQueue;
class PadKeys;
class CameraKeys;
class PadFocus;
class PadControls;
struct GlModelCopies;
struct ModelPivot;
class PartPoser;
struct ModelPicks;
class ComponentAssets;
class User;
class GlobalJsonConfig;
class HuffmanCodec;
class FontMetricsList;
struct MaterialState;
class GlCleaner;
class Atmosphere;
class Sprites;
class Fonts;
class GlRaster;
class SoftwareRaster;
class Rasteriser;
class GlRenderer;
class GlobalConfig;
class HitBarList;
class PlayerSkillXpTable;
class Inv;
class VarcDomain;
class VarpDomain;
class Preferences;
class VarpTypeList;
class VarbitTypeList;
class StructTypeList;
class SpotAnimTypeList;
class SeqTypeList;
class QuickChatPhraseTypeList;
class QuickChatCatTypeList;
class ParamTypeList;
class ObjTypeList;
class NpcTypeList;
class MsiTypeList;
class LocTypeList;
class LightTypeList;
class InvTypeList;
class IdkTypeList;
class FluTypeList;
class FloTypeList;
class EnumTypeList;
class CursorTypeList;
class BasTypeList;
class MusicPlayer;
class MidiPlayer;
class Loading;
class GameLoop;
class Archives;
class ClientScriptList;
class ReflectionCheck;
class CreateManager;
class WorldList;
class LoginManager;
class Protocol;
class PortMenuPages;
class MouseRecorder;
class MouseCursor;
class StockMarketManager;
class MiniMapPicture;
class IgnoreList;
class SmaaMenu;
class MapList;
class HeldItem;
class Cross;
class Cheat;
class Dragging;
class DisplayMode;
class MiniMap;
class FriendsList;
class ClanChat;
class ScreenAreas;
class InterfaceInput;
class Chat;
class Keyboard;
class WorldMap;
class GameView;
class Mouse;
class Selection;
class MiniMenu;
class InterfaceList;
class SceneRenderer;
class Equipment;
class Effects;
class LocChanges;
class Roofs;
class TilePick;
class Lights;
class MapLoader;
class PathFinder;
class SceneGraph;
class NpcList;
class PlayerList;
class Camera;
class MidiPcmStream;
class MixerPcmStream;

// The game in its window: what it is doing, and what it was started with.
class Client : public GameShell {
public:
    Client();  // with what has to be there before anything else of the game
    ~Client() override;

private:
    struct Parts;
    std::unique_ptr<Parts> parts_;

public:
    // ---- what it is made of ----
    Camera& camera;
    PlayerList& players;
    NpcList& npcs;
    SceneGraph& scene;
    PathFinder& pathFinder;
    MapLoader& mapLoader;
    Lights& lights;
    TilePick& tilePick;
    Roofs& roofs;
    LocChanges& locChanges;
    Effects& effects;
    Equipment& equipment;
    SceneRenderer& sceneRenderer;
    InterfaceList& interfaces;
    MiniMenu& miniMenu;
    Selection& selection;
    Mouse& mouse;
    GameView& gameView;
    WorldMap& worldMap;
    Keyboard& keyboard;
    Chat& chat;
    InterfaceInput& interfaceInput;
    ScreenAreas& screenAreas;
    ClanChat& clanChat;
    FriendsList& friendsList;
    MiniMap& miniMap;
    DisplayMode& displayMode;
    Dragging& dragging;
    Cheat& cheats;
    Cross& cross;
    HeldItem& heldItem;
    MapList& maps;
    SmaaMenu& smaaMenu;
    IgnoreList& ignoreList;
    MiniMapPicture& miniMapPicture;
    StockMarketManager& stockMarket;
    MouseCursor& mouseCursor;
    MouseRecorder& mouseRecorder;
    PortMenuPages& portMenuPages;
    Protocol& protocol;
    LoginManager& login;
    WorldList& worlds;
    CreateManager& accountCreation;
    ReflectionCheck& reflectionCheck;
    ClientScriptList& scripts;
    Archives& archives;
    GameLoop& gameLoop;
    Loading& loading;
    MidiPlayer& midiPlayer;
    MusicPlayer& musicPlayer;
    BasTypeList& basTypes;
    CursorTypeList& cursorTypes;
    EnumTypeList& enumTypes;
    FloTypeList& floTypes;
    FluTypeList& fluTypes;
    IdkTypeList& idkTypes;
    InvTypeList& invTypes;
    LightTypeList& lightTypes;
    LocTypeList& locTypes;
    MsiTypeList& msiTypes;
    NpcTypeList& npcTypes;
    ObjTypeList& objTypes;
    ParamTypeList& paramTypes;
    QuickChatCatTypeList& quickChatCategories;
    QuickChatPhraseTypeList& quickChatPhrases;
    SeqTypeList& seqTypes;
    SpotAnimTypeList& spotAnimTypes;
    StructTypeList& structTypes;
    VarbitTypeList& varbitTypes;
    VarpTypeList& varpTypes;
    Preferences& preferences;
    VarpDomain& varps;
    VarcDomain& varcs;
    Inv& inventories;
    PlayerSkillXpTable& skills;
    HitBarList& healthBars;
    GlobalConfig& config;
    GlRenderer& gl;
    Rasteriser& rasteriser;
    SoftwareRaster& raster;
    GlRaster& glRaster;
    Fonts& fonts;
    Sprites& sprites;
    Atmosphere& atmosphere;
    GlCleaner& glCleaner;
    MaterialState& materialState;
    FontMetricsList& fontMetrics;
    Owned<HuffmanCodec> chatCodec;           // null until it is loaded
    Owned<GlobalJsonConfig> jsonConfig;      // null without the file, or one that is wrong
    User& user;
    ComponentAssets& componentAssets;
    ModelPicks& picks;
    ModelPivot& pivot;
    PartPoser& partPoser;
    GlModelCopies& glModelCopies;
    PadControls& padControls;
    PadFocus& padFocus;
    PadKeys& padKeys;
    CameraKeys& cameraKeys;
    PadQueue& padQueue;
    PadSettings& padSettings;
    PadSky& padSky;
    MapLoadingScreen& mapLoadingScreen;
    PadTargets& padTargets;
    PadWalk& padWalk;
    PadWheel& padWheel;
    Flames& flames;
    TextureDetail& textureDetail;
    ServerList& servers;
    DelayedStateChange& stateChanges;
    Find& find;
    FullScreen& fullScreen;
    InterfaceDrawing& interfaceDrawing;
    MemoryMeter& memoryMeter;
    PortMenu& portMenu;
    TitleScreen& titleScreen;
    GroundItems& groundItems;
    HintArrows& hintArrows;
    ShadowMap& shadowMap;
    Occlusion& occlusion;
    SmoothMotion& smoothMotion;
    Crowd& crowd;
    NpcLimit& npcLimit;
    PlayerLimit& playerLimit;
    PlayerSight& playerSight;
    CharacterShadow& characterShadow;
    LocModels& locModels;
    NearModels& nearModels;
    MediaFiles& mediaFiles;
    SimpleModels& simpleModels;
    WelcomeScreen& welcomeScreen;
    Materials& materials;
    AreaSoundManager& areaSounds;
    SoundPlayer& soundPlayer;
    PublicServer& publicServer;
    GlModelWork& glModelWork;
    GlModelMemory& glModelMemory;
    SoftwareModelWork& softwareModelWork;
    PlayerModels& playerModels;
    ScriptStacks& scriptStacks;


    // ---- the start ----
    void start(std::vector<std::string> arguments);
    int worldListId = 1;  // the world, until another is chosen
    ServerAddress gameServer = {"", 0, 0, 0}, worldListServer = {"", 0, 0, 0};

    // What the original could be started with, or was told by the web page around it
    int modeWhere = 0;  // 0 for the real servers
    int modeWhat = 0;
    int game = 0;  // 1 for the other one that this client was made for
    int language = 0, country = 0, affiliate = 0;
    bool advertSuppressed = false;
    Text settings;

    // ---- what it is doing ----
    enum State {
        STARTING, LOADING = 5, TITLE = 10, LOADING_MAP = 25, LOADING_TITLE_MAP = 28, PLAYING = 30, RECONNECTING = 40,
        FAILED = 1000  // for good
    };
    State state = STARTING;
    void setState(State next);
    void fail(const std::string& name);
    int cycle = 0;  // 50 each second
    void startSession();  // forgets the last player's
    void clearScene();
    void reloadForRenderer();  // it's another one, and what was made for the last is of no use
    UniqueArray<int16_t> recolorPalette = UniqueArray<int16_t>(256);  // by the scripts, for the models that use it

    // ---- sound ----
    Ref<MidiPcmStream> musicStream;
    Ref<MixerPcmStream> soundStream;
    std::atomic<int64_t> connectionsRefusedUntil{0};  // new ones, for a test
    void startAudio();
    void reopenAudio();     // after a change of the settings
    void ignoreAudioGap();  // a pause of the game isn't the audio device's fault

    void mainInit() override;
    void mainLoop() override;
    void mainRedraw() override;
    void mainQuit() override;

private:
    Ref<AudioChannel> musicChannel_, soundChannel_;
    void openAudio();
    void closeAudio();
};

} // namespace rt4

#endif
