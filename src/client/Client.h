#ifndef RT4_CLIENT_H
#define RT4_CLIENT_H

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
    static Owned<Client> instance;
    Client();
    ~Client() override;

private:
    struct Parts;
    const std::unique_ptr<Parts> parts_;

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
    // @parts@


    // ---- the start ----
    static void setUp();  // what has to be there before anything else of the game
    static void start(std::vector<std::string> arguments);
    static int worldListId;  // the world, until another is chosen
    static ServerAddress gameServer, worldListServer;

    // What the original could be started with, or was told by the web page around it
    static int modeWhere;  // 0 for the real servers
    static int modeWhat;
    static int game;  // 1 for the other one that this client was made for
    static int language, country, affiliate;
    static bool advertSuppressed;
    static Text settings;

    // ---- what it is doing ----
    enum State {
        STARTING, LOADING = 5, TITLE = 10, LOADING_MAP = 25, LOADING_TITLE_MAP = 28, PLAYING = 30, RECONNECTING = 40,
        FAILED = 1000  // for good
    };
    static State state;
    static void setState(State next);
    static void fail(const std::string& name);
    static int cycle;  // 50 each second
    static void startSession();  // forgets the last player's
    static void clearScene();
    static void reloadForRenderer();  // it's another one, and what was made for the last is of no use
    static UniqueArray<int16_t> recolorPalette;  // by the scripts, for the models that use it

    // ---- sound ----
    static Ref<MidiPcmStream> musicStream;
    static Ref<MixerPcmStream> soundStream;
    static void startAudio();
    static void reopenAudio();     // after a change of the settings
    static void ignoreAudioGap();  // a pause of the game isn't the audio device's fault

    void mainInit() override;
    void mainLoop() override;
    void mainRedraw() override;
    void mainQuit() override;
};

// The client there is, for what isn't handed it yet
inline Client& theClient() { return *Client::instance; }

} // namespace rt4

#endif
