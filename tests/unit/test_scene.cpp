// SD scenes against tools/java-oracle/SceneOracle.java: loads map regions (Lumbridge, also with the
// low-detail preferences, and Port Sarim) the way LoginManager.rebuildMap does for SD, builds the scene and renders camera views with the software
// renderer. Mirrors that program line for line.
//
//   test_scene <cache dir> <golden.txt> [--hd] [--game] [<image dir>]
//
// --game draws the scene through the game frame interfaces (548, 746) with the minimap and compass,
// as the client's in-game loop does (goldens game530.txt, game530-hd.txt), then the mini menu at
// probe points (entries, tooltip, the open menu in both styles, each entry's action), then the
// server packets of tests/data/protocol530.txt read by Protocol.loop over an in-memory socket.
// --hd draws with GlRenderer into an offscreen framebuffer instead (golden scene530-hd.txt, which
// only holds for the GL driver that wrote it).
//
// --smaa with --hd --game turns SMAA on, for looking at the pictures: the golden is without it.
// With an image directory, writes every view as [hd-]<pass>-view<N>.ppm (compare with the oracle's).
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

#include "jvm/QuickExit.h"
#include "jvm/jvm.h"
#include "cache/BufferedFile.h"
#include "cache/Cache.h"
#include "cache/FileOnDisk.h"
#include "cache/Js5.h"
#include "cache/Js5Index.h"
#include "cache/Js5ResourceProvider.h"
#include "config/BasTypeList.h"
#include "config/FloTypeList.h"
#include "config/FluTypeList.h"
#include "config/GlobalConfig.h"
#include "config/IdkType.h"
#include "config/IdkTypeList.h"
#include "config/LightTypeList.h"
#include "config/LocTypeList.h"
#include "config/NpcType.h"
#include "config/NpcTypeList.h"
#include "config/SlotAnimation.h"
#include "config/SpotAnimType.h"
#include "core/Buffer.h"
#include "core/JagString.h"
#include "core/LinkedList.h"
#include "core/LocalizedText.h"
#include "core/Packet.h"
#include "graphics/FogManager.h"
#include "graphics/Fonts.h"
#include "graphics/GlRaster.h"
#include "graphics/Js5GlTextureProvider.h"
#include "net/LoginManager.h"
#include "net/Protocol.h"
#include "net/World.h"
#include "net/WorldList.h"
#include "ui/Cheat.h"
#include "ui/Cross.h"
#include "ui/Keyboard.h"
#include "ui/MiniMenu.h"
#include "ui/Mouse.h"
#include "world/Camera.h"
#include "world/CollisionMap.h"
#include "world/Equipment.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/Player.h"
#include "world/PlayerAppearance.h"
#include "world/PlayerList.h"
#include "world/ProjAnim.h"
#include "world/ProjAnimNode.h"
#include "world/SpotAnim.h"
#include "world/SpotAnimNode.h"
#include "platform/Smaa.h"
#include "graphics/GlRenderer.h"
#include "graphics/MaterialManager.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "graphics/SoftwareModel.h"
#include "graphics/Sprites.h"
#include "world/LightingManager.h"
#include "world/ParticleSystem.h"
#include "world/Shadow.h"
#include "world/ShadowManager.h"
#include "world/ShadowModelList.h"
#include "platform/jogl.h"

// after the port's headers: SDL_opengl.h brings in windows.h, whose macros (VK_TAB, MOUSE_MOVED, ...)
// would clash with jext.h's names
#define SDL_MAIN_HANDLED
#define NOMINMAX
#include <SDL.h>
#include <SDL_opengl.h>
#include "audio/AudioChannel.h"
#include "audio/MidiPcmStream.h"
#include "audio/MidiPlayer.h"
#include "audio/MixerPcmStream.h"
#include "audio/MusicPlayer.h"
#include "audio/PcmResampler.h"
#include "cache/Js5NetQueue.h"
#include "client/client.h"
#include "client/GameShell.h"
#include "config/BasType.h"
#include "config/CursorTypeList.h"
#include "config/EnumTypeList.h"
#include "config/Inv.h"
#include "config/Inv.h"
#include "config/InvTypeList.h"
#include "config/Js5QuickChatCommandDecoder.h"
#include "config/MapElementList.h"
#include "config/MsiTypeList.h"
#include "config/ObjTypeList.h"
#include "config/ParamTypeList.h"
#include "config/PlayerSkillXpTable.h"
#include "config/Preferences.h"
#include "config/QuickChatPhraseTypeList.h"
#include "config/SeqType.h"
#include "config/SeqTypeList.h"
#include "config/SpotAnimTypeList.h"
#include "config/StructTypeList.h"
#include "config/VarbitTypeList.h"
#include "config/VarcDomain.h"
#include "config/VarpDomain.h"
#include "config/VarpTypeList.h"
#include "core/HashTable.h"
#include "core/HuffmanCodec.h"
#include "core/MonotonicClock.h"
#include "core/Node.h"
#include "core/Timer.h"
#include "core/WordPack.h"
#include "graphics/FrameBuffer.h"
#include "graphics/Rasteriser.h"
#include "graphics/SoftwareFont.h"
#include "graphics/SoftwareRaster.h"
#include "net/BufferedSocket.h"
#include "net/PrivilegedRequest.h"
#include "net/ReflectionCheck.h"
#include "net/SignLink.h"
#include "script/Cs1ScriptRunner.h"
#include "script/HookRequest.h"
#include "script/ScriptRunner.h"
#include "ui/Chat.h"
#include "ui/ClanChat.h"
#include "ui/ClanMember.h"
#include "ui/Component.h"
#include "ui/ComponentPointer.h"
#include "ui/FriendsList.h"
#include "ui/IgnoreList.h"
#include "ui/InterfaceList.h"
#include "ui/Map.h"
#include "ui/MapList.h"
#include "ui/MapMarker.h"
#include "ui/MiniMap.h"
#include "ui/MouseRecorder.h"
#include "ui/StockMarketManager.h"
#include "config/MapElement.h"
#include "ui/WorldMap.h"
#include "world/ChangeLocRequest.h"
#include "world/ObjStack.h"
#include "world/ObjStackNode.h"
#include "world/PathFinder.h"
#include "world/PathingEntity.h"
#include "world/SceneGraph.h"
#include "../support/JavaText.h"
#include "platform/Net.h"

namespace rt4 { void clinitAll(); }

using namespace rt4;
using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

namespace {

class DiskProvider : public Js5ResourceProvider {
public:
    DiskProvider(const Ref<Cache>& master, const Ref<Cache>& cache, int archive) : master(master), cache(cache), archive(archive) {}

    Ref<Js5Index> fetchIndex() override {
        if (index != nullptr) return index;
        JArray<int8_t> data = master->read(archive);
        if (data == nullptr) return nullptr;
        index = jnew<Js5Index>(data, Buffer::crc32(data, data.length()));
        return index;
    }
    void prefetchGroup(int) override {}
    int getPercentageComplete(int) override { return 0; }
    JArray<int8_t> fetchGroup(int group) override {
        JArray<int8_t> data = cache->read(group);
        if (data == nullptr || data.length() <= 2) return nullptr;
        if (index->groupChecksums[group] != Buffer::crc32(0, data.length() - 2, data)) return nullptr;
        int version = ((data[data.length() - 2] & 0xFF) << 8) + (data[data.length() - 1] & 0xFF);
        if (version != (index->groupVersions[group] & 0xFFFF)) return nullptr;
        return data;
    }

    Ref<Cache> master, cache;
    int archive;
    Ref<Js5Index> index;
};

Ref<BufferedFile> dat;
Ref<Cache> master;
std::string dir;

Ref<BufferedFile> open(const std::string& path, int readBuffer) {
    return jnew<BufferedFile>(jnew<FileOnDisk>(jnew<jvm::File>(path), "r", -1LL), readBuffer, 0);
}

Ref<Js5> js5(int archive) {
    Ref<BufferedFile> idx = open(dir + "/main_file_cache.idx" + std::to_string(archive), 6000);
    return jnew<Js5>(jnew<DiskProvider>(master, jnew<Cache>(archive, dat, idx, 1000000), archive), false, false);
}

const uint64_t FNV0 = 0xcbf29ce484222325ULL;

uint64_t fnv(uint64_t h, int64_t v) {
    for (int i = 0; i < 8; i++) {
        h ^= ((uint64_t)v >> (8 * i)) & 0xFF;
        h *= 0x100000001b3ULL;
    }
    return h;
}

template <typename T>
std::string hash3(const JArray<JArray<JArray<T> > >& a) {
    uint64_t h = FNV0;
    for (int i = 0; i < a.length(); i++)
        for (int j = 0; j < a[i].length(); j++)
            for (int k = 0; k < a[i][j].length(); k++) h = fnv(h, a[i][j][k]);
    return std::to_string((long long)h);
}

// SceneOracle.PASSES: name, central zone, low-detail preferences
struct Pass { const char* name; int zoneX, zoneY; bool low; };
const Pass PASSES[] = {
    {"lumbridge", 406, 406, false},
    {"lumbridge-low", 406, 406, true},
    {"port-sarim", 374, 398, false},
};
int W = 512, H = 334;
bool game = false;

// --game: top-level interface, camera yaw target, pitch target (SceneOracle.GAME_VIEWS)
// SceneOracle.GAME_SUBS, FIXED_SLOTS, RESIZABLE_SLOTS, CHAT, CHAT_SLOT
const int GAME_SUBS[] = {752, 751, 754, 748, 749, 750, 747, 92, 320, 274, 149, 387, 271, 192, 662, 550, 551, 589, 261, 464, 187, 34};
const int FIXED_SLOTS[] = {76, 14, 9, 70, 71, 72, 73, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97};
const int RESIZABLE_SLOTS[] = {70, 23, 71, 13, 14, 15, 16, 93, 94, 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107};
const int CHAT = 137, CHAT_SLOT = 8;  // 752:8, the layer that fits the chat (see SceneOracle)

// SceneOracle.INVENTORY, CHAT_LINES
const int INVENTORY[] = {1351, 1, 590, 1, 303, 1, 315, 3, 1925, 1, 1931, 1, 2309, 1, 1265, 1, 1205, 1, 1277, 1,
                          1171, 1, 841, 1, 882, 25, 556, 25, 558, 15, 995, 25, 995, 120000, 995, 12345678, 4151, 1, 1038, 1};
struct ChatLine { const char* name; int type; const char* text; };
const ChatLine CHAT_LINES[] = {
    {"", 0, "Welcome to RuneScape."},
    {"Player 1", 2, "Hello world"},
    {"", 0, "You can't reach that."},
    {"Player 4", 2, "Selling bronze axes"},
};

// SceneOracle.OVERHEADS, OVERHEAD_TEXT
const int OVERHEADS[][7] = {
    {-2048, 0, 0, 150, 0, 0, 200},
    {-2, 1, 1, 150, 1, 12, 128},
    {-3, 9, 2, 100, 2, 5, -1},
    {-5, 10, 3, 80, -1, 0, 0},
    {0, 6, 4, 120, 1, 3, 30},
    {1, 11, 5, 60, -1, 0, 255},
    {4, 7, 0, 150, 0, 0, -1},
    {5, 8, 1, 40, 1, 99, 90},
};
const char* const OVERHEAD_TEXT[] = {"Hello world", "Wave!", "Second wave", "Shaking", "Moo", "Sliding along", "Red flash", "Glowing"};

void setOverheads() {
    for (int i = 0; i < (int)(sizeof OVERHEADS / sizeof OVERHEADS[0]); i++) {
        const int* spec = OVERHEADS[i];
        Ref<PathingEntity> e = spec[0] >= 0 ? Ref<PathingEntity>(NpcList::npcs[spec[0]]) : Ref<PathingEntity>(PlayerList::players[-spec[0] - 1]);
        e->chatMessage = javaText(OVERHEAD_TEXT[i]);
        e->chatColor = spec[1];
        e->chatEffect = spec[2];
        e->chatLoops = spec[3];
        if (spec[4] != -1) e->addHit(spec[4], client::loop, spec[5]);
        if (spec[6] != -1) {
            e->hitpointsBarVisibleUntil = client::loop + 300;
            e->hitpointsBar = spec[6];
        }
    }
}

// SceneOracle.runHookRequests
void runHookRequests() {
    Ref<LinkedList<HookRequest>> lists[] = {InterfaceList::highPriorityRequests, InterfaceList::mediumPriorityRequests, InterfaceList::lowPriorityRequests};
    for (const Ref<LinkedList<HookRequest>>& list : lists) {
        for (Ref<HookRequest> request = jvm::jcast<HookRequest>(list->removeHead()); request != nullptr; request = jvm::jcast<HookRequest>(list->removeHead())) {
            Ref<Component> source = request->source;
            if (source->createdComponentId >= 0) {
                Ref<Component> parent = InterfaceList::getComponent(source->overlayer);
                if (parent == nullptr || parent->createdComponents == nullptr || parent->createdComponents.length() <= source->createdComponentId
                    || source != parent->createdComponents[source->createdComponentId]) continue;
            }
            ScriptRunner::run(request);
        }
    }
}

void fillInventory() {
    Ref<Component> component = InterfaceList::getComponent(149 << 16);
    for (int i = 0; i < component->objTypes.length(); i++) {
        component->objTypes[i] = 0;
        component->objCounts[i] = 0;
    }
    Inv::clearContainer(93);
    for (int slot = 0; slot < (int)(sizeof INVENTORY / sizeof INVENTORY[0]) / 2; slot++) {
        component->objTypes[slot] = INVENTORY[slot * 2] + 1;
        component->objCounts[slot] = INVENTORY[slot * 2 + 1];
        Inv::updateContainer(INVENTORY[slot * 2], slot, INVENTORY[slot * 2 + 1], 93);
    }
    InterfaceList::redraw(component);
    InterfaceList::redrawActiveInterfaces();
}

const int GAME_VIEWS[][3] = {
    {548, 0, 128},
    {548, 1024, 383},
    {548, 600, 256},
    {746, 300, 300},
    {746, 1700, 200},
};

// Mini menu probes: frame interface, yaw target, pitch target, mouse x, y, styled menu (1: drawB),
// keep (1: the spell or item the click selects stays selected for the next probe). After the
// fixed frame's probes: the Magic tab (its click shows the spellbook), Wind Strike (a spell cast
// on something: MiniMenu.startTargeting), then the first scene point again, with the spell's
// entries
const int MENU_PROBES[][7] = {
    {548, 600, 256, 178, 205, 0, 0},
    {548, 600, 256, 390, 250, 1, 0},
    {548, 600, 256, 380, 85, 0, 0},
    {548, 600, 256, 395, 105, 1, 0},
    {548, 600, 256, 580, 235, 0, 0},
    {548, 600, 256, 610, 370, 1, 0},
    {548, 600, 256, 740, 480, 0, 0},
    {548, 600, 256, 742, 185, 0, 0},
    {548, 600, 256, 595, 228, 0, 1},
    {548, 600, 256, 178, 205, 0, 0},
    {746, 300, 300, 440, 250, 1, 0},
    {746, 300, 300, 382, 128, 0, 0},
    {746, 1700, 200, 265, 90, 1, 0},
    {746, 1700, 200, 232, 215, 0, 0},
};

// Player options as the server's SET_PLAYER_OPTION sets them: slot (1-8), top (0: secondary), text
struct PlayerOption { int slot; int top; const char* text; };
const PlayerOption PLAYER_OPTIONS[] = {{1, 1, "Attack"}, {3, 1, "Follow"}, {4, 1, "Trade with"}, {6, 0, "Req Assist"}};

// The styled menu as script op 5424 sets it (no script in the 530 cache uses it): fill colour,
// fill transparency, highlight colour, highlight transparency, header fill/edge, bottom fill, side
// fill, bottom edge sprites, text colour, highlighted text colour
const int STYLED_MENU[] = {0x5D5447, 64, 0xFFFFFF, 200, 23, 34, 802, 1012, 414, 0xFFFFFF, 0xFFFF00};

// the frame buffer the minimap's drawing hands the raster back to
class OracleFrameBuffer : public FrameBuffer {
public:
    OracleFrameBuffer(const JArray<int>& frame, int width, int height) {
        this->pixels = frame;
        this->width = width;
        this->height = height;
    }
    void draw(Ref<jext::java_awt_Graphics>) override {}
    void drawAt(int, int, int, Ref<jext::java_awt_Graphics>, int) override {}
    void init(int, int, Ref<jext::java_awt_Component>) override {}
};

// local tile x, y, height above the ground, pitch, yaw (SceneOracle.VIEWS)
const int VIEWS[][5] = {
    {21, 16, 1200, 383, 0},
    {21, 4, 700, 256, 1024},
    {21, 30, 700, 256, 0},
    {8, 16, 600, 200, 1536},
    {36, 16, 600, 200, 512},
    {50, 50, 900, 300, 300},
    {80, 70, 900, 300, 1700},
    {21, 16, 400, 128, 900},
    {21, 22, 600, 230, 1024},
    {21, 9, 600, 230, 0},
    {21, 14, 2400, 383, 0},
    {29, 6, 900, 256, 0},
};

// SceneOracle.NPCS: type id, local tile x, y, direction (PathingEntity.ANGLES index), idle frame
const int NPCS[][5] = {
    {0, 19, 15, 0, 0},
    {1, 21, 14, 2, 1},
    {4, 23, 15, 4, 2},
    {41, 20, 18, 6, 3},
    {81, 24, 18, 1, 0},
    {278, 18, 18, 3, 5},
    {741, 22, 17, 5, 2},
    {53, 27, 14, 7, 1},
    {50, 15, 13, 0, 4},
};

// SceneOracle.PLAYERS: slot (2047 = self), local tile x, y, direction, female, identikit variant,
// npc id (-1: none), action seq (-1: none), frame
const int PLAYERS[][9] = {
    {2047, 21, 16, 0, 0, 0, -1, -1, 0},
    {1, 20, 16, 2, 1, 1, -1, -1, 3},
    {2, 22, 15, 4, 0, 2, -1, 422, 2},
    {3, 22, 19, 6, 0, 0, 41, -1, 1},
    {4, 21, 12, 1, 1, 0, -1, -1, 5},
};
// SceneOracle.PLAYER_ITEMS: equipment slot, object id, ...
const std::vector<int> PLAYER_ITEMS[] = {
    {}, {}, {0, 1163, 3, 4587, 4, 1127, 5, 1201, 7, 1079}, {}, {1, 1007, 2, 1725, 3, 1205},
};
const int PLAYER_BAS = 1426;

int identikit(int feature, int variant) {
    for (int id = 0; id < IdkTypeList::count; id++) {
        Ref<IdkType> t = IdkTypeList::get(id);
        if (t != nullptr && t->feature == feature && !t->disable && variant-- == 0) return id;
    }
    return -1;
}

Ref<Buffer> appearance(const int* spec, const std::vector<int>& items) {
    bool female = spec[4] == 1;
    Ref<Buffer> b = jnew<Buffer>(100);
    b->p1(female ? 1 : 0);
    b->p1(255);
    b->p1(255);
    if (spec[6] != -1) {
        b->p2(65535);
        b->p2(spec[6]);
        b->p1(0);
    } else {
        for (int slot = 0; slot < 12; slot++) {
            int obj = -1;
            for (size_t i = 0; i < items.size(); i += 2)
                if (items[i] == slot) obj = items[i + 1];
            if (obj != -1) {
                int index = 0;
                while (Equipment::objIds[index] != obj) index++;
                b->p2(32768 + index);
                continue;
            }
            int kit = -1;
            for (int k = 0; k < 7; k++) {
                if (PlayerAppearance::BASE_PART_MAP[k] == slot) {
                    kit = identikit((female ? PlayerAppearance::FEMALE_FEATURES : PlayerAppearance::MALE_FEATURES)[k], spec[5]);
                }
            }
            if (kit == -1) b->p1(0);
            else b->p2(256 + kit);
        }
    }
    for (int i = 0; i < 5; i++) b->p1((spec[5] * 3 + i) % 4);
    b->p2(PLAYER_BAS);
    b->p8(5000000LL + spec[0]);
    b->p1(3);
    b->p1(3);
    b->p1(255);
    b->p1(0);
    return b;
}

// SceneOracle.PROJECTILES: spot anim, source tile x, y, target tile x, y, target, source height,
// target height, start delay, end delay, elevation pitch, arc
const int PROJECTILES[][12] = {
    {91, 21, 16, 21, 12, 0, 172, 124, 0, 60, 16, 64},
    {18, 20, 16, 24, 14, 0, 160, 120, 0, 45, 10, 32},
    {124, 23, 17, 20, 13, 2, 140, 100, 3, 50, 20, 16},
    {99, 18, 15, 22, 15, -3, 120, 120, 0, 40, -1, 0},
};
// SceneOracle.TILE_SPOTANIMS: spot anim, tile x, y, height, delay
const int TILE_SPOTANIMS[][5] = {
    {86, 20, 14, 0, 0},
    {76, 23, 13, 20, 3},
};
// SceneOracle.ENTITY_SPOTANIMS: NPC index (or -(player slot + 1)), spot anim, frame, height
const int ENTITY_SPOTANIMS[][4] = {
    {1, 92, 1, 0},
    {-3, 1, 2, 30},
};

// SceneOracle.initGl: GlRenderer.init without a canvas. A hidden window supplies the context (the
// same attributes the platform layer asks for); the frame is drawn into a framebuffer object of the
// frame size, as JOGL's offscreen drawable does for the oracle.
void initGl(const Ref<Js5>& a8, const Ref<Js5>& a13) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) throw jvm::RuntimeException(std::string("SDL_Init: ") + SDL_GetError());
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_Window* window = SDL_CreateWindow("test_scene", 0, 0, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window) throw jvm::RuntimeException(std::string("SDL_CreateWindow: ") + SDL_GetError());
    SDL_GLContext context = SDL_GL_CreateContext(window);
    if (!context || SDL_GL_MakeCurrent(window, context) != 0) throw jvm::RuntimeException(std::string("GL context: ") + SDL_GetError());

    auto genFramebuffers = (PFNGLGENFRAMEBUFFERSPROC)SDL_GL_GetProcAddress("glGenFramebuffers");
    auto bindFramebuffer = (PFNGLBINDFRAMEBUFFERPROC)SDL_GL_GetProcAddress("glBindFramebuffer");
    auto genRenderbuffers = (PFNGLGENRENDERBUFFERSPROC)SDL_GL_GetProcAddress("glGenRenderbuffers");
    auto bindRenderbuffer = (PFNGLBINDRENDERBUFFERPROC)SDL_GL_GetProcAddress("glBindRenderbuffer");
    auto renderbufferStorage = (PFNGLRENDERBUFFERSTORAGEPROC)SDL_GL_GetProcAddress("glRenderbufferStorage");
    auto framebufferRenderbuffer = (PFNGLFRAMEBUFFERRENDERBUFFERPROC)SDL_GL_GetProcAddress("glFramebufferRenderbuffer");
    auto checkFramebufferStatus = (PFNGLCHECKFRAMEBUFFERSTATUSPROC)SDL_GL_GetProcAddress("glCheckFramebufferStatus");
    if (!genFramebuffers || !bindFramebuffer || !genRenderbuffers || !bindRenderbuffer || !renderbufferStorage || !framebufferRenderbuffer
        || !checkFramebufferStatus) {
        throw jvm::RuntimeException("no framebuffer objects");
    }
    GLuint fbo, color, depth;
    genFramebuffers(1, &fbo);
    bindFramebuffer(GL_FRAMEBUFFER, fbo);
    genRenderbuffers(1, &color);
    bindRenderbuffer(GL_RENDERBUFFER, color);
    renderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, W, H);
    framebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, color);
    genRenderbuffers(1, &depth);
    bindRenderbuffer(GL_RENDERBUFFER, depth);
    renderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, W, H);
    framebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);
    if (checkFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) throw jvm::RuntimeException("framebuffer incomplete");

    GlRenderer::gl = jnew<jext::com_jogamp_opengl_GL2>();
    GlRenderer::gl->load();
    GlRenderer::gl->glLineWidth(1.0f);
    GlRenderer::enabled = true;
    GlRenderer::canvasWidth = W;
    GlRenderer::canvasHeight = H;
    int result = GlRenderer::checkContext();
    if (result != 0) throw jvm::RuntimeException("checkContext " + std::to_string(result));
    GlRenderer::initDefaultTexture();
    GlRenderer::initGlState();
    GlRenderer::gl->glClear(GL_COLOR_BUFFER_BIT);
    SoftwareModel::enableDepthSortMode();
    ShadowManager::init();
    ParticleSystem::load();
    Sprites::init(a8);
    Fonts::load(a13, a8);
    Sprites::load(a8);
    LightingManager::initLightGrid();
    MaterialManager::initNoiseTextures();
}

void readPixels(JArray<int>& pixels) {
    typedef void(APIENTRY * Finish)();
    typedef void(APIENTRY * ReadPixels)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void*);
    static Finish finish = (Finish)SDL_GL_GetProcAddress("glFinish");
    static ReadPixels readPixels = (ReadPixels)SDL_GL_GetProcAddress("glReadPixels");
    finish();
    std::vector<uint32_t> buf((size_t)W * H);
    readPixels(0, 0, W, H, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, buf.data());
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) pixels[y * W + x] = (int)(buf[(size_t)(H - 1 - y) * W + x] & 0xFFFFFF);
}

// SceneOracle.clearCaches
void clearCaches() {
    FloTypeList::clear();
    FluTypeList::clear();
    IdkTypeList::clear();
    LocTypeList::clear();
    NpcTypeList::clear();
    ObjTypeList::clear();
    SeqTypeList::clear();
    SpotAnimTypeList::clear();
    VarbitTypeList::clear();
    VarpTypeList::clear();
    BasTypeList::clear();
    LightTypeList::clear();
    PlayerAppearance::clear();
    ShadowModelList::clear();
}

int seqFrames(int seqId) {
    if (seqId == -1) return 0;
    Ref<SeqType> seq = SeqTypeList::get(seqId);
    return seq->frames == nullptr ? 0 : seq->frames.length();
}

std::ifstream golden;
int lineNo = 0, failures = 0;

void check(const std::string& line) {
    std::string want;
    lineNo++;
    if (!std::getline(golden, want)) want = "<end of golden file>";
    if (!want.empty() && want.back() == '\r') want.pop_back();
    if (line != want) {
        failures++;
        std::printf("line %d differs\n  java: %s\n  c++:  %s\n", lineNo, want.c_str(), line.c_str());
    }
}

void writePpm(const std::string& path, const JArray<int>& px) {
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return;
    std::fprintf(f, "P6\n%d %d\n255\n", W, H);
    std::vector<unsigned char> rgb((size_t)W * H * 3);
    for (int i = 0; i < W * H; i++) {
        rgb[(size_t)i * 3] = (unsigned char)(px[i] >> 16);
        rgb[(size_t)i * 3 + 1] = (unsigned char)(px[i] >> 8);
        rgb[(size_t)i * 3 + 2] = (unsigned char)px[i];
    }
    std::fwrite(rgb.data(), 1, rgb.size(), f);
    std::fclose(f);
}

// SceneOracle.setUpFrame: InterfaceList.resetToLoginScreen's set-up, with the frame and the
// sub-interfaces the server opens
void setUpFrame(int iface) {
    jvm::seedMathRandom(iface);
    InterfaceList::topLevelInterface = -1;
    InterfaceList::openInterfaces = jnew<HashTable<ComponentPointer>>(8);
    InterfaceList::reset();
    InterfaceList::topLevelInterface = iface;
    InterfaceList::layoutTopLevel(false);
    ScriptRunner::forceRedrawAllRectangles();
    InterfaceList::runOnLoadScripts(iface);
    const int* slots = iface == 548 ? FIXED_SLOTS : RESIZABLE_SLOTS;
    for (int i = 0; i < (int)(sizeof GAME_SUBS / sizeof GAME_SUBS[0]); i++) Protocol::openTopLevelInterface(GAME_SUBS[i], iface << 16 | slots[i], 1);
    Protocol::openTopLevelInterface(CHAT, 752 << 16 | CHAT_SLOT, 1);
    fillInventory();
}

// SceneOracle.drawFrame: one client cycle of the game screen (client.mainUpdate's component
// triggers, then LoginManager's in-game draw up to the menu)
void updateFrame(int iface, int yaw, int pitch);
void renderFrame(bool hd);

void drawFrame(int iface, int yaw, int pitch, bool hd) {
    updateFrame(iface, yaw, pitch);
    renderFrame(hd);
}

void updateFrame(int iface, int yaw, int pitch) {
    client::loop += 3;
    Protocol::sceneDelta = 3;
    Camera::yawTarget = yaw;
    Camera::pitchTarget = pitch;
    InterfaceList::processSubInterface(0, 0, 0, GameShell::canvasWidth, iface, 0, GameShell::canvasHeight);
    InterfaceList::transmitTimer++;
    runHookRequests();
}

// LoginManager.processInterface's draw, up to the menu
void renderFrame(bool hd) {
    InterfaceList::updateAnimations(InterfaceList::topLevelInterface);
    ScriptRunner::forceRedrawAllRectangles();
    for (int i = 0; i < InterfaceList::rectangles; i++) {
        if (InterfaceList::rectangleDirty[i]) InterfaceList::rectangleRedraw[i] = true;
        InterfaceList::rectangleDirtySnapshot[i] = InterfaceList::rectangleDirty[i];
        InterfaceList::rectangleDirty[i] = false;
    }
    for (int i = 0; i < 100; i++) InterfaceList::rectangleRedraw[i] = true;
    LoginManager::tooltipComponent = nullptr;
    Cs1ScriptRunner::gameSceneTooltipX = -1;
    InterfaceList::viewportX = -1;
    InterfaceList::mouseOverInventoryInterface = nullptr;
    if (hd) {
        GlRaster::clear();
        ScriptRunner::glSceneNeedsRender = true;
    } else {
        SoftwareRaster::clear();
    }
    InterfaceList::currentRenderLoop = client::loop;
    InterfaceList::rectangles = 0;
    Cs1ScriptRunner::renderTopLevelInterface();
    if (hd) GlRaster::resetClipRegion();
    else SoftwareRaster::resetClip();
}

// Java's "" + s for a JagString
std::string jstr(const Ref<JagString>& s) { return s == nullptr ? std::string("null") : std::string(s->toString()); }

uint64_t hashPixels(bool hd, JArray<int>& pixels) {
    if (hd) readPixels(pixels);
    uint64_t h = FNV0;
    for (int i = 0; i < pixels.length(); i++) h = fnv(h, pixels[i]);
    return h;
}

// ---- Protocol: server packets read by Protocol.loop over an in-memory socket ----

// the bytes the server has sent so far; reads take what has arrived
struct ServerStream : public jext::java_io_InputStream {
    std::vector<int8_t> data;
    size_t pos = 0;
    bool broken = false;  // the stream's "drop": the next available() throws, once

    void append(const std::vector<int8_t>& b) { data.insert(data.end(), b.begin(), b.end()); }

    int read() override { return pos < data.size() ? data[pos++] & 0xFF : -1; }

    int read(const JArray<int8_t>& b, int off, int len) override {
        if (pos >= data.size()) return -1;
        int n = (int)std::min((size_t)len, data.size() - pos);
        for (int i = 0; i < n; i++) b[off + i] = data[pos + i];
        pos += n;
        return n;
    }

    int available() override {
        if (broken) {
            broken = false;
            throw jvm::IOException("dropped");
        }
        return (int)(data.size() - pos);
    }
};

struct NullOutput : public jext::java_io_OutputStream {
    void write(int) override {}
};

int64_t strHash(const Ref<JagString>& s) {
    if (s == nullptr) return -1LL;
    uint64_t h = FNV0;
    for (int i = 0; i < s->length(); i++) h = fnv(h, s->charAt(i));
    return (int64_t)h;
}

template <typename T> int countList(const Ref<LinkedList<T>>& list) {
    int n = 0;
    for (Ref<Node> node = list->head(); node != nullptr; node = list->next()) n++;
    return n;
}

std::string inv(int id) {
    std::string b;
    for (int slot = 0; slot < 28; slot++) {
        int type = Inv::getItemType(id, slot);
        if (type != -1) b += " " + std::to_string(slot) + ":" + std::to_string(type) + "x" + std::to_string(Inv::getItemCount(id, slot));
    }
    return b;
}

std::string sll(uint64_t h) { return std::to_string((long long)h); }
std::string sbool(bool b) { return b ? "true" : "false"; }

// tile, position, queue, angle, animations, facing, last hit, health bar, chat, forced move, slot anims
std::string entity(const Ref<PathingEntity>& e) {
    std::string b = std::to_string(e->movementQueueX[0]) + "," + std::to_string(e->movementQueueY[0]) + "," + std::to_string(e->xFine) + ","
                    + std::to_string(e->yFine) + ",q" + std::to_string(e->movementQueueSize) + ",a" + std::to_string(e->currentAngle) + "/"
                    + std::to_string(e->targetAngle) + ",s" + std::to_string(e->seqId) + "/" + std::to_string(e->movementSeqId) + "/"
                    + std::to_string(e->spotAnimId) + ",f" + std::to_string(e->faceEntity) + "/" + std::to_string(e->faceX) + "/"
                    + std::to_string(e->faceY) + ",h" + std::to_string(e->hitDamages[0]) + "/" + std::to_string(e->hitTypes[0]) + "/"
                    + std::to_string(e->hitpointsBar) + ",c" + jstr(e->chatMessage) + ",m" + std::to_string(e->forceMoveDestX) + "/"
                    + std::to_string(e->forceMoveCyclesToDest);
    int slots = 0;
    if (e->slotAnimations != nullptr)
        for (int i = 0; i < e->slotAnimations.length(); i++)
            if (e->slotAnimations[i] != nullptr) slots += e->slotAnimations[i]->seqId + 1;
    return b + ",sl" + std::to_string(slots);
}

void printProtocolState() {
    uint64_t varp = FNV0, varc = FNV0, varcstr = FNV0, stats = FNV0;
    for (int i = 0; i < VarpDomain::varp.length(); i++) varp = fnv(varp, VarpDomain::varp[i]);
    for (int i = 0; i < VarcDomain::varcs.length(); i++) varc = fnv(varc, VarcDomain::varcs[i]);
    for (int i = 0; i < VarcDomain::varcstrs.length(); i++) varcstr = fnv(varcstr, strHash(VarcDomain::varcstrs[i]));
    for (int i = 0; i < 25; i++) {
        stats = fnv(stats, PlayerSkillXpTable::experience[i]);
        stats = fnv(stats, PlayerSkillXpTable::boostedLevels[i]);
        stats = fnv(stats, PlayerSkillXpTable::baseLevels[i]);
    }
    check("  vars varp=" + sll(varp) + " varc=" + sll(varc) + " varcstr=" + sll(varcstr) + " stats=" + sll(stats) + " run=" + std::to_string(Player::runEnergy)
          + " weight=" + std::to_string(Player::weight) + " reboot=" + std::to_string(Player::rebootTimer) + " verify=" + std::to_string(Protocol::verifyId));
    std::string chat = "  chat size=" + std::to_string(Chat::size) + " filters=" + std::to_string(Chat::publicFilter) + "," + std::to_string(Chat::privateFilter)
                       + "," + std::to_string(Chat::tradeFilter);
    for (int i = 0; i < 6; i++)
        chat += " [" + std::to_string(Chat::types[i]) + "|" + jstr(Chat::names[i]) + "|" + jstr(Chat::clans[i]) + "|" + jstr(Chat::messages[i]) + "]";
    check(chat);
    check("  inv 93" + inv(93) + " 94" + inv(94));
    std::string ui = "  ui top=" + std::to_string(InterfaceList::topLevelInterface) + " walk=" + jstr(MiniMenu::walkText) + " opt2=" + jstr(Player::options[1])
                     + " minimap=" + std::to_string(MiniMap::state);
    Ref<MapMarker> marker = MiniMap::hintMapMarkers[0];
    ui += " hint=" + (marker == nullptr ? std::string("none") : std::to_string(marker->type) + "," + std::to_string(marker->actorTargetId) + ","
                                                                    + std::to_string(marker->arrowSpriteId) + "," + std::to_string(marker->playerModelId));
    for (int k = 1; k <= 5; k++) {
        Ref<Component> c = InterfaceList::getComponent(241 << 16 | k);
        char color[16];
        std::snprintf(color, sizeof color, "%x", (unsigned)c->color);
        ui += " 241:" + std::to_string(k) + "=" + sbool(c->hidden) + "," + std::to_string(c->modelType) + ":" + std::to_string(c->modelId) + ","
              + std::to_string(c->modelSeqId) + "," + std::to_string(c->x) + "," + std::to_string(c->y) + "," + color + "," + std::to_string(c->modelZoom)
              + "," + jstr(c->text);
    }
    check(ui);
    check("  camera type=" + std::to_string(Camera::cameraType) + " yaw=" + std::to_string((int)Camera::yawTarget) + " pitch="
          + std::to_string((int)Camera::pitchTarget) + " shake=" + sbool(Camera::customCameraActive[1]) + "," + std::to_string(Camera::cameraJitter[1]));
    std::string social = "  social state=" + std::to_string(FriendsList::state) + " friends=" + std::to_string(FriendsList::size);
    for (int i = 0; i < FriendsList::size; i++)
        social += " " + jstr(FriendsList::usernames[i]) + "/" + std::to_string(FriendsList::worlds[i]) + "/" + std::to_string(FriendsList::ranks[i]) + "/"
                  + sbool(FriendsList::sameGame[i]);
    social += " ignores=" + std::to_string(IgnoreList::size);
    for (int i = 0; i < IgnoreList::size; i++) social += " " + jstr(IgnoreList::usernames[i]);
    social += " clan=" + jstr(ClanChat::name) + "/" + jstr(ClanChat::owner) + "/" + std::to_string(ClanChat::size);
    for (int i = 0; i < ClanChat::size; i++)
        social += " " + jstr(ClanChat::members[i]->username) + "/" + std::to_string(ClanChat::members[i]->world) + "/" + std::to_string((int)ClanChat::members[i]->rank);
    social += " ge0=" + sbool(StockMarketManager::offers[0] != nullptr);
    check(social);
    std::string world = "  world proj=" + std::to_string(countList(SceneGraph::projectiles)) + " spot=" + std::to_string(countList(SceneGraph::spotanims))
                        + " locreq=" + std::to_string(countList(ChangeLocRequest::queue));
    for (int x = 16; x < 24; x++) {
        for (int y = 16; y < 24; y++) {
            Ref<LinkedList<ObjStackNode>> stack = SceneGraph::objStacks[Player::plane][x][y];
            if (stack == nullptr) continue;
            world += " obj@" + std::to_string(x) + "," + std::to_string(y);
            for (Ref<ObjStackNode> node = stack->head(); node != nullptr; node = stack->next())
                world += ":" + std::to_string(node->value->type) + "x" + std::to_string(node->value->amount);
        }
    }
    // (after LOGOUT every slot is empty)
    world += " npc1=" + (NpcList::npcs[1] == nullptr ? std::string("-") : std::to_string(NpcList::npcs[1]->seqId)) + " npc2="
             + (NpcList::npcs[2] == nullptr ? std::string("-") : std::to_string(NpcList::npcs[2]->spotAnimId)) + " p1="
             + (PlayerList::players[1] == nullptr ? std::string("-") : std::to_string(PlayerList::players[1]->spotAnimId)) + " self=" + std::to_string(PlayerList::self->movementQueueX[0]) + ","
             + std::to_string(PlayerList::self->movementQueueY[0]) + "," + std::to_string(Player::plane);
    check(world);
    std::string players = "  players size=" + std::to_string(PlayerList::size);
    for (int i = -1; i < PlayerList::size; i++) {
        int id = i < 0 ? 2047 : PlayerList::ids[i];
        Ref<Player> p = i < 0 ? PlayerList::self : PlayerList::players[id];
        players += " " + std::to_string(id) + ":" + jstr(p->username) + "," + std::to_string(p->appearance == nullptr ? 0 : p->appearance->getAppearanceHash())
                   + "," + entity(p);
    }
    check(players);
    std::string npcs = "  npcs size=" + std::to_string(NpcList::size);
    for (int i = 0; i < NpcList::size; i++) {
        Ref<Npc> n = NpcList::npcs[NpcList::ids[i]];
        npcs += " " + std::to_string(NpcList::ids[i]) + ":" + std::to_string(n->type->id) + "," + entity(n);
    }
    check(npcs);
}

std::vector<int8_t> hexBytes(const std::string& s) {
    std::vector<int8_t> b(s.size() / 2);
    for (size_t i = 0; i < b.size(); i++) b[i] = (int8_t)std::stoi(s.substr(i * 2, 2), nullptr, 16);
    return b;
}

// A login: LoginManager.startLogin with what the applet would have set. LoginManager.loop then
// opens the socket through the stand-in SignLink, which answers in the next cycle. With hop, no
// world is chosen: LoginManager.loopAuto asks the world list server first.
void login(const std::string& user, const std::string& password, bool hop) {
    jvm::seedMathRandom(532LL);  // the login keys and resetGameSessionState's camera drift
    client::advertSuppressed = true;  // step 8 would call the browser (ZAP/UNZAP) through the SignLink
    Player::worldId = hop ? -1 : 1;
    client::settings = JagString::text("oracle");  // the applet's "settings" parameter
    // the game ports as client.init sets them for a live world (the stand-in ignores the port;
    // a login that times out switches to the other)
    client::defaultPort = 43594;
    client::alternatePort = 443;
    client::port = client::defaultPort;
    client::worldListDefaultPort = 43594;
    client::worldListAlternatePort = 443;
    client::worldListPort = client::worldListDefaultPort;
    LoginManager::startLogin(javaText(user), javaText(password), 0);
}

// Every socket the client has made, in order, so each cycle prints what they sent. A socket's
// writer thread request (2) holds the socket.
std::vector<Ref<BufferedSocket> > sockets;

// The stand-in SignLink's own thread refuses each writer thread request (2) as soon as it is
// queued, as BufferedSocket.close waits for the answer. The caller holds the SignLink's monitor.
void refuseThreads(const Ref<SignLink>& signLink) {
    Ref<PrivilegedRequest> prev;
    for (Ref<PrivilegedRequest> r = signLink->requestQueueHead; r != nullptr; r = r->next) {
        if (r->type != 2) {
            prev = r;
            continue;
        }
        if (prev == nullptr) signLink->requestQueueHead = r->next;
        else prev->next = r->next;
        if (signLink->requestQueueTail == r) signLink->requestQueueTail = prev;
        sockets.push_back(jvm::jcast<BufferedSocket>(r->objectArg));
        r->status = 2;
    }
}

volatile bool stopRefuser = false;

// The stand-in SignLink (the stream's "signlink" directive) answers the requests queued since the
// last cycle, as its thread would: a socket on the server stream; reverse DNS "oracle.example"; a
// URL opened, or failed when it ends in "fail" (Java's result is the exception); anything else
// refused (status 2)
std::string answerRequests(const Ref<SignLink>& signLink, const Ref<ServerStream>& stream) {
    Ref<PrivilegedRequest> r;
    {
        JSYNCHRONIZED(signLink->monitor);
        refuseThreads(signLink);
        r = signLink->requestQueueHead;
        signLink->requestQueueHead = nullptr;
        signLink->requestQueueTail = nullptr;
    }
    std::string b;
    for (; r != nullptr; r = r->next) {
        std::string arg = r->stringArg.empty() ? std::string("-") : std::string(r->stringArg);
        b += " " + std::to_string(r->type) + ":" + std::to_string(r->intArg1) + ":" + std::to_string(r->intArg2) + ":" + arg;
        if (r->type == 1) {
            r->result = Ref<jvm::JObject>(jext::java_net_Socket::fromStreams(stream, jnew<NullOutput>()));
            r->status = 1;
        } else if (r->type == 3) {
            r->result = Ref<jvm::JObject>(jvm::boxString("oracle.example"));
            r->status = 1;
        } else if (r->type == 16) {
            bool fail = arg.size() >= 4 && arg.compare(arg.size() - 4, 4, "fail") == 0;
            r->result = fail ? Ref<jvm::JObject>(jvm::boxString("failed")) : Ref<jvm::JObject>();
            r->status = 1;
        } else {
            r->status = 2;
        }
    }
    return b.empty() ? std::string(" none") : b;
}

// SceneOracle.runProtocol: the server's packets from tests/data/protocol530.txt
// (tools/java-oracle/protocol-stream.py), one cycle at a time: each cycle's packets arrive,
// Protocol.loop reads and applies them (and sends the client's own packets), then the screen is drawn
void runProtocol(bool hd, const std::string& images, JArray<int>& pixels) {
    std::vector<std::string> lines;
    {
        std::ifstream in(dir + "/../../tests/data/protocol530.txt");
        if (!in) throw std::runtime_error("tests/data/protocol530.txt not found next to " + dir);
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            lines.push_back(line);
        }
    }
    setUpFrame(548);
    Ref<ServerStream> stream = jnew<ServerStream>();
    // (kept here too: LOGOUT closes the socket and drops Protocol.socket)
    Ref<BufferedSocket> socket = jnew<BufferedSocket>(jext::java_net_Socket::fromStreams(stream, jnew<NullOutput>()), Ref<SignLink>());
    Protocol::socket = socket;
    sockets.assign(1, socket);
    // a writer thread that never runs: BufferedSocket.write only queues the bytes
    Ref<PrivilegedRequest> writer = jnew<PrivilegedRequest>();
    writer->status = 2;  // failed, so closing the socket (LOGOUT, the end of the run) does not wait for it
    socket->thread = writer;
    Protocol::inboundBuffer->setKey(JArray<int>{61, 72, 83, 94});
    Protocol::inboundBuffer->offset = 0;
    Protocol::opcode = -1;
    Protocol::outboundBuffer->offset = 0;
    MouseRecorder::instance = jnew<MouseRecorder>();
    // the sound effects mixer as client.mainLoad sets it up, without an audio device
    AudioChannel::sampleRate = 22050;
    client::soundStream = jnew<MixerPcmStream>();
    client::resampler = jnew<PcmResampler>(GlobalConfig::AUDIO_SAMPLE_RATE, AudioChannel::sampleRate);
    // and the music player (MidiPlayer over a MidiPcmStream)
    client::musicStream = jnew<MidiPcmStream>();
    client::musicStream->init();
    MidiPlayer::init(client::musicStream, client::js5Archive15, client::js5Archive14, client::js5Archive4);
    // a canvas that is never shown: Fonts.drawTextOnScreen (the loading message) draws through it
    GameShell::canvas = jnew<jext::java_awt_Canvas>();
    // client.mainLoad's chat codec (public chat is Huffman coded)
    WordPack::init(jnew<HuffmanCodec>(client::js5Archive10->fetchFile(JagString::EMPTY, client::HUFFMAN_GROUP)));
    QuickChatPhraseTypeList::init(client::js5Archive25, client::js5Archive24, jnew<Js5QuickChatCommandDecoder>());
    // GameShell.run's frame timer, which rebuildMap resets
    GameShell::timer = Timer::create();
    // a JS5 connection that is down (client.js5NetQueue is never null in the client), and the
    // title song client.mainLoad looks up: LOGOUT returns to the title screen and plays it
    client::js5NetQueue = jnew<Js5NetQueue>();
    // the login's session reset (client.java's varc loop): -1 is "unset" to the scripts, and the
    // chatbox's key script takes typing only while varc 130 is -1
    for (int i = 0; i < VarcDomain::varcs.length(); i++) VarcDomain::varcs[i] = -1;
    MusicPlayer::titleSong = client::js5Archive6->getGroupId(client::TITLE_SONG);
    client::gameState = 30;
    int c = -1;
    std::string label;
    std::vector<std::string> loginAs;
    std::vector<int> mouseAt;
    std::vector<int8_t> typed;
    std::vector<int8_t> pending;
    bool installSignLink = false;
    bool drop = false;
    int stall = 0;
    int listen = 0;
    std::string listened;
    bool fetchWorlds = false;
    int fetched = 0;
    Ref<SignLink> signLink;
    std::thread refuser;
    std::string answered;
    jvm::String osName = SignLink::osName;
    for (size_t li = 0; li <= lines.size(); li++) {
        std::string line = li < lines.size() ? lines[li] : "cycle";
        if (!line.empty() && line[0] == '#') continue;
        std::vector<std::string> parts;
        for (size_t start = 0;;) {
            size_t sp = line.find(' ', start);
            parts.push_back(line.substr(start, sp - start));
            if (sp == std::string::npos) break;
            start = sp + 1;
        }
        if (parts[0] == "packet") {
            int opcode = std::stoi(parts[1]);
            std::vector<int8_t> payload = parts.size() > 2 ? hexBytes(parts[2]) : std::vector<int8_t>();
            int length = Protocol::PACKET_LENGTHS[opcode];
            int n = (int)payload.size();
            pending.push_back((int8_t)opcode);
            if (length == -1) pending.push_back((int8_t)n);
            else if (length == -2) {
                pending.push_back((int8_t)(n >> 8));
                pending.push_back((int8_t)n);
            } else if (length != n) check("  packet " + std::to_string(opcode) + " has " + std::to_string(n) + " bytes, the client reads " + std::to_string(length));
            pending.insert(pending.end(), payload.begin(), payload.end());
            continue;
        }
        if (parts[0] == "raw") {
            std::vector<int8_t> data = hexBytes(parts[1]);
            pending.insert(pending.end(), data.begin(), data.end());
            continue;
        }
        if (parts[0] == "login") {
            loginAs = parts;
            continue;
        }
        if (parts[0] == "type") {
            typed = hexBytes(parts[1]);
            continue;
        }
        if (parts[0] == "worldlist") {
            fetchWorlds = true;
            continue;
        }
        if (parts[0] == "drop") {
            drop = true;
            continue;
        }
        if (parts[0] == "listen") {
            listen = std::stoi(parts[1]);
            continue;
        }
        if (parts[0] == "stall") {
            stall = std::stoi(parts[1]);
            continue;
        }
        if (parts[0] == "signlink") {
            installSignLink = true;
            continue;
        }
        if (parts[0] == "mouse") {
            mouseAt = {std::stoi(parts[1]), std::stoi(parts[2]), std::stoi(parts[3]), std::stoi(parts[4]), std::stoi(parts[5])};
            continue;
        }
        if (c >= 0) {
            // the cycle so far is complete: deliver it, run Protocol.loop and draw
            stream->append(pending);
            int before = stream->available();
            std::string result = "ok";
            // a second passes between cycles, whatever the clients' speed: the 500 ms that
            // DelayedStateChange holds a CLIENT_SETVARC back always ends before the next cycle
            MonotonicClock::leapMillis += 1000;
            if (installSignLink) {
                // (URL_OPEN asks the SignLink to open the URL only on Windows)
                GameShell::signLink = signLink = jnew<SignLink>();
                SignLink::osName = "windows";
                installSignLink = false;
                stopRefuser = false;
                Ref<SignLink> sl = signLink;
                refuser = std::thread([sl] {
                    JSYNCHRONIZED(sl->monitor);
                    while (!stopRefuser) {
                        refuseThreads(sl);
                        sl->monitor.wait();
                    }
                });
            }
            if (signLink != nullptr) answered = answerRequests(signLink, stream);
            stream->broken = drop;
            drop = false;
            try {
                // client.mainLoop: a map the server asked for (game state 25) is built before the packets are read
                client::loop++;
                if (listen > 0) {
                    // (listen: the audio thread mixes this much before the cycle)
                    uint64_t heard = FNV0;
                    for (int k = 0; k < listen; k++) {
                        JArray<int> sound(441), chunk(441);
                        client::soundStream->read(sound, 0, 441);
                        client::musicStream->read(chunk, 0, 441);
                        for (int i = 0; i < chunk.length(); i++) heard = fnv(heard, chunk[i]);
                    }
                    listened = "  listen " + std::to_string(listen) + " music=" + sll(heard) + " playing=" + sbool(MidiPlayer::isPlaying()) + " state=" + std::to_string(MidiPlayer::state)
                               + " jingle=" + sbool(MidiPlayer::jingle) + " song=" + std::to_string(MusicPlayer::groupId);
                    listen = 0;
                }
                MidiPlayer::loop();
                if (!loginAs.empty()) {
                    std::vector<std::string> as;
                    as.swap(loginAs);  // (once, even if startLogin throws)
                    login(as[1], as[2], as.size() > 3 && as[3] == "hop");
                }
                if (!typed.empty()) {
                    // Keyboard.keyTyped for each character, Keyboard.keyPressed's typed entry for Enter
                    for (int8_t b : typed) {
                        Keyboard::typedCodeQueue[Keyboard::typedQueueWriterIndex] = b == '\n' ? Keyboard::KEY_ENTER : -1;
                        Keyboard::typedCharQueue[Keyboard::typedQueueWriterIndex] = b == '\n' ? -1 : b & 0xFF;
                        Keyboard::typedQueueWriterIndex = (Keyboard::typedQueueWriterIndex + 1) & 0x7F;
                    }
                    typed.clear();
                }
                // client.mainLoop: the keys typed since the last cycle become readable
                Keyboard::loop();
                if (!mouseAt.empty()) {
                    // the mouse as Mouse.loop leaves it for this cycle (and where the frame's
                    // menu is built); the click time is the cycle's second
                    Mouse::lastMouseX = ScriptRunner::interfaceMouseX = mouseAt[0];
                    Mouse::lastMouseY = ScriptRunner::interfaceMouseY = mouseAt[1];
                    Mouse::pressedButton = mouseAt[2];
                    Keyboard::pressedKeys[Keyboard::KEY_CTRL] = (mouseAt[4] & 1) != 0;
                    Keyboard::pressedKeys[Keyboard::KEY_SHIFT] = (mouseAt[4] & 2) != 0;
                    if (mouseAt[3] != 0) {
                        Mouse::clickButton = 1;
                        Mouse::clickX = mouseAt[0];
                        Mouse::clickY = mouseAt[1];
                        Mouse::clickTime = 1000LL * c;
                    }
                    mouseAt.clear();
                }
                // (28: in HD the login screen's own map, after a logout)
                if (client::gameState == 25 || client::gameState == 28) LoginManager::rebuildMap();
                // client.mainLoop on the login screen (its mainUpdate and the account creation
                // and auto-login steps are left out: they only run the login screen's interface)
                if (client::gameState == 10) {
                    // the world switcher's script op, polled each cycle
                    if (fetchWorlds) fetched = WorldList::fetch();
                    LoginManager::loopAuto();
                    LoginManager::loop();
                    // (stall: as many more cycles of the main loop with nothing new)
                    for (int k = 0; k < stall; k++) {
                        LoginManager::loopAuto();
                        LoginManager::loop();
                    }
                }
                if (client::gameState == 30) Protocol::loop();
                else if (client::gameState == 40) {
                    // client.mainLoop while the connection is lost: log in again
                    LoginManager::loop();
                    if (LoginManager::reply != -3) {
                        if (LoginManager::reply == 15) LoginManager::reconnect();
                        else if (LoginManager::reply != 2) LoginManager::processLogout();
                    }
                }
                // client.mainRedraw starts a song once its instruments are in; each call resolves
                // a few more of them, and the client redraws many times a tick, so call it until
                // the song starts (at most 100 times, as test_sound does)
                for (int k = 0; k < 100 && MidiPlayer::state == 2; k++) if (MidiPlayer::tryStartLoadedSong()) break;
            } catch (const jvm::Throwable& t) {
                result = t.getClassName();
            }
            Mouse::clickButton = 0;  // a click lasts one cycle
            int read = before - stream->available();
            std::string sent;
            std::vector<Ref<BufferedSocket> > all;
            if (signLink != nullptr) {
                JSYNCHRONIZED(signLink->monitor);
                refuseThreads(signLink);  // (a socket that wrote for the first time may still wait for the other thread)
                all = sockets;
            } else {
                all = sockets;
            }
            for (const Ref<BufferedSocket>& sk : all) {
                JArray<int8_t> buf = sk->buffer;
                int rp = sk->readPointer, wp = sk->writePointer;
                if (buf != nullptr) {
                    for (; rp != wp; rp = (rp + 1) % 5000) {
                        char hex[3];
                        std::snprintf(hex, sizeof hex, "%02x", buf[rp] & 0xFF);
                        sent += hex;
                    }
                }
                sk->readPointer = wp;
            }
            try {
                // (client.mainRedraw draws the interfaces only when one is open: none is
                // between a login and the server's first IF_OPENTOP)
                if (InterfaceList::topLevelInterface != -1) renderFrame(hd);
            } catch (const jvm::Throwable& t) {
                result += "/" + std::string(t.getClassName());
            }
            uint64_t h = hashPixels(hd, pixels);
            // one cycle (20 ms) of the mixed sound effects
            JArray<int> samples(441);
            client::soundStream->read(samples, 0, samples.length());
            uint64_t audio = FNV0;
            for (int i = 0; i < samples.length(); i++) audio = fnv(audio, samples[i]);
            samples = JArray<int>(441);
            client::musicStream->read(samples, 0, samples.length());
            uint64_t music = FNV0;
            for (int i = 0; i < samples.length(); i++) music = fnv(music, samples[i]);
            check("cycle " + std::to_string(c) + " " + label + " " + result + " read=" + std::to_string(read) + " left=" + std::to_string(stream->available())
                  + " sent=" + sent + " audio=" + sll(audio) + " music=" + sll(music) + " pixels=" + sll(h));
            if (!listened.empty()) {
                // (then: after the cycle's Protocol.loop)
                check(listened + " then playing=" + sbool(MidiPlayer::isPlaying()) + " state=" + std::to_string(MidiPlayer::state) + " jingle=" + sbool(MidiPlayer::jingle));
                listened.clear();
            }
            if (stall > 0) {
                check("  stall " + std::to_string(stall) + " loops=" + std::to_string(LoginManager::loops) + " errors=" + std::to_string(LoginManager::errors)
                      + " port=" + std::to_string(client::port) + " hop=" + std::to_string(LoginManager::hopLoops) + "," + std::to_string(LoginManager::hopErrors) + ","
                      + std::to_string(client::worldListPort));
                stall = 0;
            }
            check("  login state=" + std::to_string(client::gameState) + " step=" + std::to_string(LoginManager::step) + " reply=" + std::to_string(LoginManager::reply)
                  + " staff=" + std::to_string(LoginManager::staffModLevel) + " self=" + std::to_string(PlayerList::selfId) + " member=" + sbool(LoginManager::playerMember)
                  + "," + sbool(LoginManager::mapMembers) + " name=" + std::to_string(Player::name37)
                  + " hop=" + std::to_string(LoginManager::hopTime) + " disallow=" + std::to_string(LoginManager::disallowResult));
            // the drag: the component and the slot under the mouse (MiniMenu.clickedInventoryIndex;
            // the slot picked up is InterfaceList.mouseOverInventoryObjectIndex, the deob swapped
            // the names), then the first and sixth objects of the inventory component (149:0)
            Ref<Component> dragged = InterfaceList::clickedInventoryComponent;
            Ref<Component> inv = InterfaceList::getComponent(149 << 16);
            check("  drag "
                  + (dragged == nullptr ? std::string("-")
                                        : std::to_string(dragged->id) + ":" + std::to_string(MiniMenu::clickedInventoryIndex) + ","
                                              + std::to_string(InterfaceList::clickedInventoryComponentCycle) + "," + sbool(InterfaceList::draggingClickedInventoryObject))
                  + " over=" + std::to_string(InterfaceList::mouseOverInventoryInterface == nullptr ? -1 : InterfaceList::mouseOverInventoryInterface->id) + ":"
                  + std::to_string(InterfaceList::mouseOverInventoryObjectIndex) + " objs="
                  + (inv == nullptr || inv->objTypes == nullptr ? std::string("-") : std::to_string(inv->objTypes[0]) + "," + std::to_string(inv->objTypes[5]))
                  + " cheat=" + sbool(SeqType::applyTweening) + "," + sbool(Cheat::shiftClick) + "," + sbool(Cheat::qaOpTest) + ","
                  + std::to_string(PathFinder::collisionMaps[0]->flags[50][50]));
            printProtocolState();
            if (signLink != nullptr) {
                Ref<PrivilegedRequest> lastLog = Player::lastLogAddress;
                Ref<PrivilegedRequest> openUrl = Protocol::openUrlRequest;
                check("  signlink answered=" + answered + " lastlog="
                      + (lastLog == nullptr ? std::string("-")
                                            : std::to_string(lastLog->intArg2) + "/" + std::to_string(lastLog->status) + "/"
                                                  + (lastLog->result == nullptr ? std::string("null") : std::string(jvm::jcast<jvm::JStringBox>(lastLog->result)->value)))
                      + " settings=" + jstr(client::settings) + " url=" + jstr(ScriptRunner::url) + " newtab=" + sbool(Protocol::newTab) + " openurl="
                      + (openUrl == nullptr ? std::string("-") : std::to_string(openUrl->type) + "/" + std::to_string(openUrl->status))
                      + " checks=" + std::to_string(countList(ReflectionCheck::queue)));
            }
            if (fetchWorlds) {
                std::string w = "  worldlist fetch=" + std::to_string(fetched) + " step=" + std::to_string(WorldList::step) + " loaded="
                                + sbool(WorldList::loaded);
                if (WorldList::loaded) {
                    w += " ids=" + std::to_string(WorldList::minId) + "-" + std::to_string(WorldList::maxId) + " checksum=" + std::to_string(WorldList::checksum);
                    for (int i = 0; i < WorldList::sorted.length(); i++) {
                        Ref<World> world = WorldList::sorted[i];
                        w += " " + std::to_string(world->id) + ":" + jstr(world->hostname) + ":" + jstr(world->activity) + ":" + std::to_string(world->players)
                             + ":" + std::to_string(world->flags);
                    }
                }
                check(w);
                fetchWorlds = false;
            }
            if (!images.empty()) writePpm(images + "/" + (hd ? "hd-" : "") + "protocol-" + std::to_string(c) + ".ppm", pixels);
        }
        c++;
        label = parts.size() > 1 ? parts[1] : "end";
        pending.clear();
    }
    Protocol::socket = nullptr;
    if (signLink != nullptr) {
        {
            JSYNCHRONIZED(signLink->monitor);
            stopRefuser = true;
            signLink->monitor.notifyAll();
        }
        refuser.join();
    }
    sockets.clear();
    GameShell::signLink = nullptr;
    SignLink::osName = osName;
    client::gameState = 10;
    Cheat::qaOpTest = false;  // typed in the cheat cycles; no command turns it off
}

// ---- SceneOracle's world map (interface 755): the map loads in steps as the client draws it, then
// is dragged, zoomed and panned ----

const int WORLD_MAP = 755;

// A component's position on screen: its own plus its layers', less their scroll
void screenPosition(Ref<Component> c, int& x, int& y) {
    x = 0;
    y = 0;
    for (; c != nullptr; c = c->overlayer == -1 ? nullptr : InterfaceList::getComponent(c->overlayer)) {
        x += c->x;
        y += c->y;
        if (c->overlayer != -1) {
            Ref<Component> parent = InterfaceList::getComponent(c->overlayer);
            x -= parent->scrollX;
            y -= parent->scrollY;
        }
    }
}

Ref<Component> worldMapComponent(int clientCode) {
    for (const Ref<Component>& c : InterfaceList::components[WORLD_MAP]) if (c != nullptr && c->clientCode == clientCode) return c;
    return nullptr;
}

template <typename T> int countNodes(const Ref<LinkedList<T>>& list) {
    int n = 0;
    for (Ref<Node> node = list->head(); node != nullptr; node = list->next()) n++;
    return n;
}

// One cycle: the mouse, the components (dragging the map), Protocol.loop's zoom and scroll, then the draw
void worldMapFrame(const std::string& label, int mouseX, int mouseY, int pressed, int click, bool hd, const std::string& images, JArray<int>& pixels) {
    std::string result = "ok";
    try {
        Mouse::lastMouseX = ScriptRunner::interfaceMouseX = mouseX;
        Mouse::lastMouseY = ScriptRunner::interfaceMouseY = mouseY;
        Mouse::pressedButton = pressed;
        Mouse::clickButton = click;
        Mouse::clickX = mouseX;
        Mouse::clickY = mouseY;
        updateFrame(WORLD_MAP, 0, 0);
        if (WorldMap::component != nullptr) WorldMap::updateZoomAndScroll();
        renderFrame(hd);
    } catch (const jvm::Throwable& t) {
        result = t.getClassName();
    }
    Mouse::clickButton = 0;  // a click lasts one cycle
    int64_t h = hashPixels(hd, pixels);
    check("worldmap " + label + " " + result + " load=" + std::to_string(WorldMap::loadPercentage) + " zoom=" + std::to_string((int)(WorldMap::zoom * 1000.0F)) + ","
          + std::to_string((int)(WorldMap::targetZoom * 1000.0F)) + " view=" + std::to_string(WorldMap::viewX) + "," + std::to_string(WorldMap::viewY)
          + " pan=" + std::to_string(WorldMap::panTargetX) + "," + std::to_string(WorldMap::panTargetY) + " viewport=" + std::to_string(Cs1ScriptRunner::worldMapViewportX) + ","
          + std::to_string(Cs1ScriptRunner::worldMapViewportY) + "," + std::to_string(WorldMap::viewportWidth) + "x" + std::to_string(WorldMap::viewportHeight)
          + " drag=" + std::to_string(InterfaceList::worldMapDragState) + " pulse=" + std::to_string(WorldMap::highlightPulseCount) + ","
          + std::to_string(Cs1ScriptRunner::mapHighlightPulseCounter) + " pixels=" + std::to_string(h));
    if (!images.empty()) writePpm(images + "/" + (hd ? "hd-" : "") + "worldmap-" + label + ".ppm", pixels);
}

// Not compared with Java (its glyphs differ by a few pixels; test_mapfont compares them): the
// loading steps the oracles skip, 70 to 100, make the eight fonts, and the map then draws its labels.
void runWorldMapFonts(bool hd, const std::string& images, JArray<int>& pixels) {
    WorldMap::highlightPulseCount = 0;  // so that only the labels change the picture
    int64_t plain = 0, labelled = 0;
    std::string result = "ok";
    try {
        renderFrame(hd);
        plain = hashPixels(hd, pixels);
        WorldMap::loadPercentage = 70;
        for (int f = 0; f < 10 && WorldMap::loadPercentage < 100; f++) renderFrame(hd);
        renderFrame(hd);
        labelled = hashPixels(hd, pixels);
    } catch (const jvm::Throwable& t) {
        result = std::string(t.getClassName()) + " " + t.what();
    }
    bool fonts = WorldMap::font11 != nullptr && WorldMap::font12 != nullptr && WorldMap::font14 != nullptr && WorldMap::font17 != nullptr
                 && WorldMap::font19 != nullptr && WorldMap::font22 != nullptr && WorldMap::font26 != nullptr && WorldMap::font30 != nullptr;
    if (result != "ok" || !fonts || WorldMap::loadPercentage != 100 || plain == labelled) {
        failures++;
        std::printf("world map fonts: %s load=%d fonts=%d labels %s\n", result.c_str(), WorldMap::loadPercentage, fonts ? 1 : 0,
                    plain == labelled ? "not drawn" : "drawn");
    }
    if (!images.empty()) writePpm(images + "/" + (hd ? "hd-" : "") + "worldmap-labels.ppm", pixels);
}

void runWorldMap(bool hd, const std::string& images, JArray<int>& pixels) {
    jvm::seedMathRandom(WORLD_MAP);
    // WorldMap's static initializer tints the map by two random amounts, drawn before any seed
    // (clinitAll): draw them again as it does, from the seeded random (SceneOracle stores them too)
    WorldMap::randomLightOffset = jvm::d2i(jvm::mathRandom() * 33.0) - 16;
    WorldMap::randomHueOffset = jvm::d2i(jvm::mathRandom() * 17.0) - 8;
    // (then WorldMap.load starts the view near the player, give or take 5)
    // let go of the keys the protocol's last cycles held: a ctrl-click on the map is a staff teleport
    Keyboard::pressedKeys[Keyboard::KEY_CTRL] = false;
    Keyboard::pressedKeys[Keyboard::KEY_SHIFT] = false;
    InterfaceList::topLevelInterface = -1;
    InterfaceList::openInterfaces = jnew<HashTable<ComponentPointer>>(8);
    InterfaceList::reset();
    InterfaceList::topLevelInterface = WORLD_MAP;
    InterfaceList::layoutTopLevel(false);
    ScriptRunner::forceRedrawAllRectangles();
    InterfaceList::runOnLoadScripts(WORLD_MAP);
    // client.mainLoad's map list, and the script op (5205) that picks the surface map
    MapList::init(Sprites::mapfunctions, client::js5Archive23);
    WorldMap::switchMap(JagString::text("main"));
    Ref<rt4::Map> map = WorldMap::currentMap;
    check("worldmap maps=" + std::to_string(countNodes(MapList::maps)) + " main=" + jstr(map->name) + " zoom=" + std::to_string(map->defaultZoom) + " display="
          + std::to_string(map->displayMinX) + "," + std::to_string(map->displayMaxX) + "," + std::to_string(map->displayMinZ) + "," + std::to_string(map->displayMaxZ)
          + " origin=" + std::to_string(map->originX) + "," + std::to_string(map->originY));
    Ref<Component> view = worldMapComponent(1400);
    int vx, vy;
    screenPosition(view, vx, vy);
    int cx = vx + view->width / 2, cy = vy + view->height / 2;
    // the loading bar, a step a frame, up to the labels
    for (int f = 0; f < 10 && WorldMap::loadPercentage < 70; f++) worldMapFrame("load" + std::to_string(f), 0, 0, 0, 0, hd, images, pixels);
    // the fonts (70 to 100) are drawn by AWT in Java and by a TrueType face in C++, so they cannot
    // match: the oracles skip them, and with no font WorldMap.renderMapLabels draws no labels
    WorldMap::loadPercentage = 100;
    check("worldmap loaded origin=" + std::to_string(WorldMap::originX) + "," + std::to_string(WorldMap::originY) + " size=" + std::to_string(WorldMap::width) + "x"
          + std::to_string(WorldMap::length) + " labels=" + std::to_string(WorldMap::labels->count) + " elements=" + std::to_string(countNodes(WorldMap::mapElements))
          + " colors=" + std::to_string(FloTypeList::capacity));
    worldMapFrame("map", 0, 0, 0, 0, hd, images, pixels);
    // a drag: clicked at the centre, moved 60 left and 40 up, moved on, let go
    worldMapFrame("press", cx, cy, 1, 1, hd, images, pixels);
    worldMapFrame("drag", cx - 60, cy - 40, 1, 0, hd, images, pixels);
    worldMapFrame("drag2", cx - 100, cy + 30, 1, 0, hd, images, pixels);
    worldMapFrame("release", cx - 100, cy + 30, 0, 0, hd, images, pixels);
    // the zoom buttons' script ops: zoom to 100% over a few frames
    WorldMap::setTargetZoom(100);
    for (int f = 0; f < 4; f++) worldMapFrame("zoom" + std::to_string(f), 0, 0, 0, 0, hd, images, pixels);
    // pan to Lumbridge castle, and pulse the map icons of one function
    WorldMap::panToCoords(3222, 3218);
    WorldMap::highlightMapElement(1);
    for (int f = 0; f < 6; f++) worldMapFrame("pan" + std::to_string(f), 0, 0, 0, 0, hd, images, pixels);
    runWorldMapFonts(hd, images, pixels);
    Mouse::pressedButton = 0;
    Mouse::lastMouseX = Mouse::lastMouseY = ScriptRunner::interfaceMouseX = ScriptRunner::interfaceMouseY = 0;
    WorldMap::clear(false);
}

// SceneOracle.runGame
void runGame(const std::string& name, bool hd, const std::string& images, JArray<int>& pixels) {
    jvm::seedMathRandom(531LL);
    bool minimap = MiniMap::renderMap(Player::plane);
    if (minimap) LightingManager::minimapRenderedPlane = Player::plane;
    ScriptRunner::updateRoofRemovalMode();
    check(std::string("minimap ") + (minimap ? "true" : "false") + " locs=" + std::to_string(MiniMap::locs));
    Camera::cameraType = 1;
    Camera::cameraX = PlayerList::self->xFine;
    Camera::cameraY = PlayerList::self->yFine;
    ScriptRunner::loadingScene = false;
    setOverheads();
    Chat::size = 0;
    for (const ChatLine& line : CHAT_LINES) Chat::add(javaText(line.name), line.type, javaText(line.text));
    MiniMenu::walkText = LocalizedText::WALKHERE;  // client's login reset
    for (const PlayerOption& option : PLAYER_OPTIONS) {
        Player::options[option.slot - 1] = javaText(option.text);
        Player::cursors[option.slot - 1] = -1;
        Player::secondaryOptions[option.slot - 1] = option.top == 0;
    }
    LoginManager::menuFillColor = STYLED_MENU[0];
    LoginManager::menuFillTransparency = STYLED_MENU[1];
    LoginManager::menuHighlightColor = STYLED_MENU[2];
    LoginManager::menuHighlightTransparency = STYLED_MENU[3];
    LoginManager::menuHeaderFillSpriteId = STYLED_MENU[4];
    LoginManager::menuHeaderEdgeSpriteId = STYLED_MENU[5];
    LoginManager::menuBottomFillSpriteId = STYLED_MENU[6];
    LoginManager::menuSideFillSpriteId = STYLED_MENU[7];
    LoginManager::menuBottomEdgeSpriteId = STYLED_MENU[8];
    LoginManager::menuTextColor = STYLED_MENU[9];
    LoginManager::menuHighlightTextColor = STYLED_MENU[10];
    // the outbound cipher as login keys it, with a fixed seed
    Protocol::outboundBuffer->setKey(JArray<int>{11, 22, 33, 44});
    Protocol::outboundBuffer->offset = 0;
    ScriptRunner::interfaceMouseX = -1;
    ScriptRunner::interfaceMouseY = -1;
    int iface = -1;
    for (int v = 0; v < (int)(sizeof GAME_VIEWS / sizeof GAME_VIEWS[0]); v++) {
        const int* view = GAME_VIEWS[v];
        std::string result = "ok";
        try {
            if (view[0] != iface) {
                iface = view[0];
                setUpFrame(iface);
            }
            drawFrame(iface, view[1], view[2], hd);
        } catch (const jvm::Throwable& t) {
            result = t.getClassName();
        }
        uint64_t h = hashPixels(hd, pixels);
        check("game " + std::to_string(v) + " interface=" + std::to_string(view[0]) + " yaw=" + std::to_string(view[1])
              + " pitch=" + std::to_string(view[2]) + " " + result + " cam=" + std::to_string(Camera::renderX) + ","
              + std::to_string(Camera::renderY) + "," + std::to_string(Camera::renderZ) + " pixels=" + std::to_string((long long)h));
        if (!images.empty()) writePpm(images + "/" + (hd ? "hd-" : "") + "game-" + name + "-" + std::to_string(v) + ".ppm", pixels);
    }
    // The mini menu: the mouse at each probe point, the entries that picking and the components
    // add (with the tooltip drawn), then the menu opened as a click opens it and drawn
    for (int p = 0; p < (int)(sizeof MENU_PROBES / sizeof MENU_PROBES[0]); p++) {
        const int* probe = MENU_PROBES[p];
        std::string result = "ok";
        try {
            if (probe[0] != iface) {
                iface = probe[0];
                setUpFrame(iface);
            }
            Cs1ScriptRunner::isMenuOpen = false;
            InterfaceList::useStyledMenu = probe[5] != 0;
            // LoginManager.processInterface
            ScriptRunner::interfaceMouseX = probe[3];
            ScriptRunner::interfaceMouseY = probe[4];
            MiniMenu::size = 1;
            MiniMenu::ops[0] = LocalizedText::CANCEL;
            MiniMenu::opBases[0] = JagString::EMPTY;
            MiniMenu::actions[0] = 1005;
            MiniMenu::cursors[0] = MiniMenu::defaultCursorId;
            drawFrame(iface, probe[1], probe[2], hd);
            MiniMenu::sort();
            if (LoginManager::tooltipComponent != nullptr) {
                MiniMenu::renderTooltip(LoginManager::tooltipComponent, Cs1ScriptRunner::tooltipRenderY, Cs1ScriptRunner::tooltipRenderX);
            } else if (Cs1ScriptRunner::gameSceneTooltipX != -1) {
                MiniMenu::renderTooltip(nullptr, InterfaceList::viewportX, Cs1ScriptRunner::gameSceneTooltipX);
            }
        } catch (const jvm::Throwable& t) {
            result = t.getClassName();
        }
        uint64_t h = hashPixels(hd, pixels);
        check("menu " + std::to_string(p) + " interface=" + std::to_string(probe[0]) + " mouse=" + std::to_string(probe[3]) + ","
              + std::to_string(probe[4]) + " " + result + " picked=" + std::to_string(MiniMenu::pickResultCount) + " size="
              + std::to_string(MiniMenu::size) + " pixels=" + std::to_string((long long)h));
        if (!images.empty()) writePpm(images + "/" + (hd ? "hd-" : "") + "menu-" + name + "-" + std::to_string(p) + ".ppm", pixels);
        for (int i = 0; i < MiniMenu::size; i++) {
            check("  " + std::to_string(i) + " " + jstr(MiniMenu::getOp(i)) + " action=" + std::to_string(MiniMenu::actions[i])
                  + " cursor=" + std::to_string(MiniMenu::cursors[i]) + " key=" + std::to_string((long long)MiniMenu::keys[i]) + " args="
                  + std::to_string(MiniMenu::intArgs1[i]) + "," + std::to_string(MiniMenu::intArgs2[i]));
        }
        result = "ok";
        try {
            // a click where the mouse is (ScriptRunner.layoutMiniMenu opens the menu)
            Mouse::clickX = probe[3];
            Mouse::clickY = probe[4];
            MiniMenu::clickProcessingState = 0;
            ScriptRunner::layoutMiniMenu();
            // the mouse moved onto the top entry, which the menu highlights
            Mouse::lastMouseX = InterfaceList::menuX + 10;
            Mouse::lastMouseY = InterfaceList::menuY + 31;
            drawFrame(iface, probe[1], probe[2], hd);
            MiniMenu::sort();
            if (Cs1ScriptRunner::isMenuOpen) {
                if (InterfaceList::useStyledMenu) MiniMenu::drawB();
                else MiniMenu::drawA();
            }
        } catch (const jvm::Throwable& t) {
            result = t.getClassName();
        }
        h = hashPixels(hd, pixels);
        check("menu " + std::to_string(p) + " open=" + (Cs1ScriptRunner::isMenuOpen ? "true" : "false") + " styled="
              + (InterfaceList::useStyledMenu ? "true" : "false") + " " + result + " at=" + std::to_string(InterfaceList::menuX) + ","
              + std::to_string(InterfaceList::menuY) + " " + std::to_string(InterfaceList::menuWidth) + "x"
              + std::to_string(InterfaceList::menuHeight) + " pixels=" + std::to_string((long long)h));
        if (!images.empty()) writePpm(images + "/" + (hd ? "hd-" : "") + "menu-" + name + "-" + std::to_string(p) + "-open.ppm", pixels);
        Cs1ScriptRunner::isMenuOpen = false;
        InterfaceList::useStyledMenu = false;
        // every entry chosen in turn (MiniMenu.doAction), top first: the packets it sends
        for (int i = MiniMenu::size - 1; i >= 1; i--) {
            result = "ok";
            try {
                MiniMenu::doAction(i);
            } catch (const jvm::Throwable& t) {
                result = t.getClassName();
            }
            std::string bytes;
            for (int b = 0; b < Protocol::outboundBuffer->offset; b++) {
                char hex[3];
                std::snprintf(hex, sizeof hex, "%02x", Protocol::outboundBuffer->data[b] & 0xFF);
                bytes += hex;
            }
            Protocol::outboundBuffer->offset = 0;
            check("  do " + std::to_string(i) + " " + result + " sent=" + bytes + " cross=" + std::to_string(Cross::type) + ","
                  + std::to_string(Cross::x) + "," + std::to_string(Cross::y) + " target=" + std::to_string(MiniMenu::itemTargetMode) + ","
                  + (MiniMenu::isTargeting ? "true" : "false"));
        }
        MiniMenu::itemTargetMode = 0;
        MiniMenu::isTargeting = false;
        // a left click at the probe point (Protocol.processDefaultAction, menu closed): the top
        // entry through MiniMenu.processClick, or an inventory object picked up to drag
        result = "ok";
        try {
            Mouse::clickButton = 1;
            Mouse::clickX = probe[3];
            Mouse::clickY = probe[4];
            Protocol::processDefaultAction();
        } catch (const jvm::Throwable& t) {
            result = t.getClassName();
        }
        std::string bytes;
        for (int b = 0; b < Protocol::outboundBuffer->offset; b++) {
            char hex[3];
            std::snprintf(hex, sizeof hex, "%02x", Protocol::outboundBuffer->data[b] & 0xFF);
            bytes += hex;
        }
        Protocol::outboundBuffer->offset = 0;
        check("  click " + result + " sent=" + bytes + " state=" + std::to_string(MiniMenu::clickProcessingState) + " open="
              + sbool(Cs1ScriptRunner::isMenuOpen) + " drag="
              + std::to_string(InterfaceList::clickedInventoryComponent == nullptr ? -1 : InterfaceList::clickedInventoryComponent->id) + ","
              + std::to_string(InterfaceList::mouseOverInventoryObjectIndex) + " target=" + std::to_string(MiniMenu::itemTargetMode) + ","
              + sbool(MiniMenu::isTargeting));
        Mouse::clickButton = 0;
        MiniMenu::clickProcessingState = 0;
        Cs1ScriptRunner::isMenuOpen = false;
        InterfaceList::clickedInventoryComponent = nullptr;
        if (probe[6] == 0) {
            MiniMenu::itemTargetMode = 0;
            MiniMenu::isTargeting = false;
        }
    }
    if (name == "lumbridge") {
        runProtocol(hd, images, pixels);
        runWorldMap(hd, images, pixels);
    }
}

int run(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: %s <cache dir> <golden.txt> [--hd] [--game] [<image dir>]\n", argv[0]);
        return 2;
    }
    dir = argv[1];
    golden.open(argv[2], std::ios::binary);
    if (!golden) { std::fprintf(stderr, "cannot open %s\n", argv[2]); return 2; }
    bool hd = false;
    std::string images;
    for (int i = 3; i < argc; i++) {
        if (std::string(argv[i]) == "--hd") hd = true;
        else if (std::string(argv[i]) == "--game") game = true;
        else if (std::string(argv[i]) == "--smaa") platform::Smaa::setPreset(platform::Smaa::HIGH);
        else images = argv[i];
    }

    rt4::clinitAll();

    dat = open(dir + "/main_file_cache.dat2", 5200);
    Ref<BufferedFile> idx255 = open(dir + "/main_file_cache.idx255", 6000);
    master = jnew<Cache>(255, dat, idx255, 500000);
    Ref<Js5> a[29];
    if (game) {
        for (int i = 0; i <= 28; i++) a[i] = js5(i);
        client::js5Archive0 = a[0]; client::js5Archive1 = a[1]; client::js5Archive2 = a[2]; client::js5Archive3 = a[3];
        client::js5Archive4 = a[4]; client::js5Archive5 = a[5]; client::js5Archive6 = a[6]; client::js5Archive7 = a[7];
        client::js5Archive8 = a[8]; client::js5Archive9 = a[9]; client::js5Archive10 = a[10]; client::js5Archive11 = a[11];
        client::js5Archive12 = a[12]; client::js5Archive13 = a[13]; client::js5Archive14 = a[14]; client::js5Archive15 = a[15];
        client::js5Archive16 = a[16]; client::js5Archive17 = a[17]; client::js5Archive18 = a[18]; client::js5Archive19 = a[19];
        client::js5Archive20 = a[20]; client::js5Archive21 = a[21]; client::js5Archive22 = a[22]; client::js5Archive23 = a[23];
        client::js5Archive24 = a[24]; client::js5Archive25 = a[25]; client::js5Archive26 = a[26]; client::js5Archive27 = a[27];
        W = 765;
        H = 503;
        GameShell::canvasWidth = W;
        GameShell::canvasHeight = H;
    } else {
        for (int i : {0, 1, 2, 5, 7, 8, 9, 13, 16, 17, 18, 19, 20, 21, 22, 26}) a[i] = js5(i);
    }

    if (!game) {
    FloTypeList::init(a[2]);
    FluTypeList::init(a[2]);
    LocTypeList::init(a[16], a[7]);
    NpcTypeList::init(a[7], a[18]);
    ObjTypeList::init(a[19], nullptr, a[7]);
    SeqTypeList::init(a[1], a[20], a[0]);
    BasTypeList::init(a[2]);
    SpotAnimTypeList::init(a[7], a[21]);
    VarbitTypeList::init(a[22]);
    VarpTypeList::init(a[2]);
    LightTypeList::init(a[2]);
    IdkTypeList::init(a[7], a[2]);
    Equipment::init();
    }
    PlayerAppearance::destinationBodyColors = PlayerAppearance::GAME0_DESTINATION_BODY_COLORS;
    PlayerAppearance::sourceSkinColors = PlayerAppearance::GAME0_SOURCE_SKIN_COLORS;
    PlayerAppearance::destinationSkinColors = PlayerAppearance::GAME0_DESTINATION_SKIN_COLORS;
    PlayerAppearance::sourceBodyColors = PlayerAppearance::GAME0_SOURCE_BODY_COLORS;
    for (int i = 0; i < 4; i++) PathFinder::collisionMaps[i] = jnew<CollisionMap>(104, 104);
    JArray<int> pixels(W * H);
    SoftwareRaster::setSize(pixels, W, H);
    if (game) jvm::seedMathRandom(529LL);
    if (hd) initGl(a[8], a[13]);
    if (game) {
        SoftwareRaster::frameBuffer = jnew<OracleFrameBuffer>(pixels, W, H);
        if (!hd) {
            Sprites::init(a[8]);
            Fonts::load(a[13], a[8]);
            Sprites::load(a[8]);
        }
        ParamTypeList::init(a[2]);
        FloTypeList::init(a[2]);
        FluTypeList::init(a[2]);
        IdkTypeList::init(a[7], a[2]);
        LocTypeList::init(a[16], a[7]);
        NpcTypeList::init(a[7], a[18]);
        ObjTypeList::init(a[19], Fonts::p11FullSoftware, a[7]);
        StructTypeList::init(a[2]);
        SeqTypeList::init(a[1], a[20], a[0]);
        BasTypeList::init(a[2]);
        SpotAnimTypeList::init(a[7], a[21]);
        VarbitTypeList::init(a[22]);
        VarpTypeList::init(a[2]);
        InterfaceList::init(a[13], a[8], a[3], a[7]);
        InvTypeList::init(a[2]);
        EnumTypeList::init(a[17]);
        LightTypeList::init(a[2]);
        CursorTypeList::init(a[2], a[8]);
        MsiTypeList::init(a[2], a[8]);
        Equipment::init();
    }

    bool textures = Preferences::highDetailTextures, groundTextures = Preferences::manyGroundTextures;
    bool decor = Preferences::showGroundDecorations;
    int shadows = Preferences::sceneryShadowsType;
    bool lighting = Preferences::highDetailLighting, water = Preferences::highWaterDetail;
    bool characterShadows = Preferences::characterShadowsOn;
    for (const Pass& pass : PASSES) {
        std::string name = pass.name;
        int zoneX = pass.zoneX, zoneY = pass.zoneY;
        bool low = pass.low;
        Preferences::highDetailTextures = low ? false : textures;
        Preferences::manyGroundTextures = low ? false : groundTextures;
        Preferences::showGroundDecorations = low ? false : decor;
        Preferences::sceneryShadowsType = low ? 0 : shadows;
        Preferences::characterShadowsOn = !low && characterShadows;
        Preferences::highDetailLighting = !low && lighting;
        Preferences::highWaterDetail = !low && water;
        check("pass " + name + " zone=" + std::to_string(zoneX) + "," + std::to_string(zoneY) + " low=" + (low ? "true" : "false") + (hd ? " hd" : ""));

        clearCaches();
        Ref<Js5GlTextureProvider> textureProvider = jnew<Js5GlTextureProvider>(a[9], a[26], a[8], 20, !Preferences::highDetailTextures);
        Rasteriser::unpackTextures(textureProvider);
        if (hd) textureProvider->setCapacity(200);
        jvm::seedMathRandom(530LL);
        Rasteriser::setBrightness(hd && Preferences::highDetailLighting ? 0.7f : 0.8f);

        SceneGraph::centralZoneX = zoneX;
        SceneGraph::centralZoneY = zoneY;
        SceneGraph::centralPlane = 0;
        Camera::originX = (zoneX - 6) * 8;
        Camera::originY = zoneY * 8 - 48;
        JArray<int> zeroKey(4);
        LoginManager::regionBitPacked = JArray<int>(4);
        LoginManager::mapFilesBuffer = JArray<JArray<int8_t> >(4);
        LoginManager::locationMapFilesBuffer = JArray<JArray<int8_t> >(4);
        LoginManager::underWaterMapFilesBuffer = JArray<JArray<int8_t> >(4);
        LoginManager::underWaterLocationsMapFilesBuffer = JArray<JArray<int8_t> >(4);
        int r = 0;
        for (int rx = (zoneX - 6) / 8; rx <= (zoneX + 6) / 8; rx++) {
            for (int ry = (zoneY - 6) / 8; ry <= (zoneY + 6) / 8; ry++) {
                LoginManager::regionBitPacked[r] = (rx << 8) + ry;
                int m = a[5]->getGroupId(javaText("m" + std::to_string(rx) + "_" + std::to_string(ry)));
                int l = a[5]->getGroupId(javaText("l" + std::to_string(rx) + "_" + std::to_string(ry)));
                LoginManager::mapFilesBuffer[r] = m == -1 ? JArray<int8_t>() : a[5]->fetchFile(m, 0);
                LoginManager::locationMapFilesBuffer[r] = l == -1 ? JArray<int8_t>() : a[5]->fetchFile(l, zeroKey, 0);
                JArray<int8_t> md = LoginManager::mapFilesBuffer[r], ld = LoginManager::locationMapFilesBuffer[r];
                check("region " + std::to_string(rx) + "_" + std::to_string(ry) + " m=" + std::to_string(md == nullptr ? -1 : md.length())
                      + " l=" + std::to_string(ld == nullptr ? -1 : ld.length()));
                if (hd) {
                    int um = a[5]->getGroupId(javaText("um" + std::to_string(rx) + "_" + std::to_string(ry)));
                    int ul = a[5]->getGroupId(javaText("ul" + std::to_string(rx) + "_" + std::to_string(ry)));
                    LoginManager::underWaterMapFilesBuffer[r] = um == -1 ? JArray<int8_t>() : a[5]->fetchFile(um, 0);
                    LoginManager::underWaterLocationsMapFilesBuffer[r] = ul == -1 ? JArray<int8_t>() : a[5]->fetchFile(ul, 0);
                    JArray<int8_t> umd = LoginManager::underWaterMapFilesBuffer[r], uld = LoginManager::underWaterLocationsMapFilesBuffer[r];
                    check("underwater " + std::to_string(rx) + "_" + std::to_string(ry) + " m=" + std::to_string(umd == nullptr ? -1 : umd.length())
                          + " l=" + std::to_string(uld == nullptr ? -1 : uld.length()));
                }
                r++;
            }
        }

        SceneGraph::hueJitter = 0;
        SceneGraph::lightnessJitter = 0;
        bool underwater = false;
        if (hd && Preferences::highWaterDetail) {
            for (int i = 0; i < 4; i++) {
                if (LoginManager::underWaterLocationsMapFilesBuffer[i] != nullptr || LoginManager::underWaterMapFilesBuffer[i] != nullptr) underwater = true;
            }
        }
        jvm::seedMathRandom(530LL);
        SceneGraph::init(hd ? GlobalConfig::TILE_DISTANCE : 25, underwater);
        for (int i = 0; i < 4; i++) PathFinder::collisionMaps[i]->clear();
        for (int i = 0; i < 4; i++)
            for (int x = 0; x < 104; x++)
                for (int y = 0; y < 104; y++) SceneGraph::renderFlags[i][x][y] = 0;
        if (hd) {
            ShadowManager::shadowMapImage->clear();
            for (int i = 0; i < 13; i++)
                for (int j = 0; j < 13; j++) ShadowManager::shadows[i][j]->outputToSprite = true;
            LightingManager::clearLightGrid();
            FogManager::setDefaultChunksAtmosphere();
        }
        SceneGraph::load(false);
        LoginManager::readStaticTerrain(false);
        if (hd) FogManager::setLightPosition(PLAYERS[0][2] >> 3, PLAYERS[0][1] >> 3);
        LoginManager::readStaticLocs(false);
        check("loaded heights=" + hash3(SceneGraph::surfaceTileHeights) + " flags=" + hash3(SceneGraph::renderFlags)
              + " overlays=" + hash3(SceneGraph::tileOverlays) + " underlays=" + hash3(SceneGraph::tileUnderlays));
        SceneGraph::buildScene(PathFinder::collisionMaps, false);
        if (hd) LightingManager::buildLightGrid();
        SceneGraph::setBaseLevel(SceneGraph::allLevelsAreVisible() ? 0 : SceneGraph::firstVisibleLevel);
        SceneGraph::unload();
        if (underwater) {
            SceneGraph::setUnderwater(true);
            SceneGraph::load(true);
            LoginManager::readStaticTerrain(true);
            LoginManager::readStaticLocs(true);
            SceneGraph::buildScene(PathFinder::collisionMaps, true);
            SceneGraph::unload();
            SceneGraph::setUnderwater(false);
        }
        if (hd) {
            for (int x = 0; x < 13; x++)
                for (int y = 0; y < 13; y++) ShadowManager::shadows[x][y]->buildShadowMesh(SceneGraph::tileHeights[0], x * 8, y * 8);
        }
        uint64_t col = FNV0;
        for (int i = 0; i < 4; i++) {
            const JArray<JArray<int> >& f = PathFinder::collisionMaps[i]->flags;
            for (int x = 0; x < f.length(); x++)
                for (int y = 0; y < f[x].length(); y++) col = fnv(col, f[x][y]);
        }
        check("built firstVisibleLevel=" + std::to_string(SceneGraph::firstVisibleLevel) + " heights=" + hash3(SceneGraph::surfaceTileHeights)
              + " collision=" + std::to_string((long long)col) + " sceneryLen=" + std::to_string(SceneGraph::sceneryLen)
              + " occluders=" + std::to_string(SceneGraph::occluderCount)
              + " jitter=" + std::to_string(SceneGraph::hueJitter) + "," + std::to_string(SceneGraph::lightnessJitter)
              + " rng=" + std::to_string((long long)jvm::doubleToRawLongBits(jvm::mathRandom())));

        for (int i = 0; i < NpcList::size; i++) NpcList::npcs[NpcList::ids[i]] = nullptr;
        NpcList::size = 0;
        for (int n = 0; n < (int)(sizeof NPCS / sizeof NPCS[0]); n++) {
            const int* spec = NPCS[n];
            Ref<Npc> npc = jnew<Npc>();
            NpcList::npcs[n] = npc;
            NpcList::ids[NpcList::size++] = n;
            npc->lastSeenLoop = client::loop;
            npc->setNpcType(NpcTypeList::get(spec[0]));
            npc->setSize(npc->type->size);
            npc->targetAngle = npc->currentAngle = PathingEntity::ANGLES[spec[3]];
            npc->turnSpeed = npc->type->rotationspeed;
            npc->basTypeId = npc->type->bastypeid;
            npc->teleport(npc->getSize(), spec[1], spec[2], true);
            int idle = npc->getBasType()->idleAnimationId;
            int frames = 0;
            if (idle != -1) {
                Ref<SeqType> seq = SeqTypeList::get(idle);
                frames = seq->frames == nullptr ? 0 : seq->frames.length();
                if (frames > 0) {
                    npc->movementSeqId = idle;
                    npc->movementSeqFrame = spec[4] % frames;
                    npc->movementSeqNextFrame = (spec[4] + 1) % frames;
                    npc->movementSeqDelayClock = 1;
                }
            }
            check("npc " + std::to_string(spec[0]) + " " + (npc->type->name == nullptr ? std::string("null") : npc->type->name->toString())
                  + " size=" + std::to_string(npc->type->size) + " bas=" + std::to_string(npc->basTypeId) + " idle=" + std::to_string(idle)
                  + " frames=" + std::to_string(frames) + " at=" + std::to_string(npc->xFine) + "," + std::to_string(npc->yFine));
        }

        for (int i = 0; i < PlayerList::size; i++) PlayerList::players[PlayerList::ids[i]] = nullptr;
        PlayerList::size = 0;
        for (int n = 0; n < (int)(sizeof PLAYERS / sizeof PLAYERS[0]); n++) {
            const int* spec = PLAYERS[n];
            Ref<Player> player = jnew<Player>();
            PlayerList::players[spec[0]] = player;
            if (spec[0] == 2047) PlayerList::self = player;
            else PlayerList::ids[PlayerList::size++] = spec[0];
            player->lastSeenLoop = client::loop;
            player->teleport(player->getSize(), spec[1], spec[2], true);
            player->decodeAppearance(appearance(spec, PLAYER_ITEMS[n]));
            player->targetAngle = player->currentAngle = PathingEntity::ANGLES[spec[3]];
            int idle = player->getBasType()->idleAnimationId;
            int frames = 0;
            if (idle != -1) {
                Ref<SeqType> seq = SeqTypeList::get(idle);
                frames = seq->frames == nullptr ? 0 : seq->frames.length();
                if (frames > 0) {
                    player->movementSeqId = idle;
                    player->movementSeqFrame = spec[8] % frames;
                    player->movementSeqNextFrame = (spec[8] + 1) % frames;
                    player->movementSeqDelayClock = 1;
                }
            }
            int actionFrames = 0;
            if (spec[7] != -1) {
                Ref<SeqType> seq = SeqTypeList::get(spec[7]);
                actionFrames = seq->frames == nullptr ? 0 : seq->frames.length();
                if (actionFrames > 0) {
                    player->seqId = spec[7];
                    player->seqFrame = spec[8] % actionFrames;
                    player->seqNextFrame = (spec[8] + 1) % actionFrames;
                    player->seqDelay = 0;
                    player->seqDelayClock = 1;
                }
            }
            check("player " + std::to_string(spec[0]) + " " + (player->username == nullptr ? std::string("null") : player->username->toString())
                  + " size=" + std::to_string(player->getSize()) + " bas=" + std::to_string(player->basTypeId) + " idle=" + std::to_string(idle)
                  + " frames=" + std::to_string(frames) + " action=" + std::to_string(spec[7]) + " frames=" + std::to_string(actionFrames)
                  + " hash=" + std::to_string(player->appearance->getAppearanceHash()) + " at=" + std::to_string(player->xFine) + ","
                  + std::to_string(player->yFine));
        }

        client::loop = 0;
        SceneGraph::projectiles->clear();
        SceneGraph::spotanims->clear();
        for (const auto& spec : PROJECTILES) {
            int srcX = spec[1] * 128 + 64, srcY = spec[2] * 128 + 64, dstX = spec[3] * 128 + 64, dstY = spec[4] * 128 + 64;
            Ref<ProjAnim> proj = jnew<ProjAnim>(spec[0], Player::plane, srcX, srcY, SceneGraph::getTileHeight(Player::plane, srcX, srcY) - spec[6],
                                                client::loop + spec[8], spec[9] + client::loop, spec[10], spec[11], spec[5], spec[7]);
            proj->setTarget(dstY, client::loop + spec[8], -spec[7] + SceneGraph::getTileHeight(Player::plane, dstX, dstY), dstX);
            SceneGraph::projectiles->addTail(jnew<ProjAnimNode>(proj));
            check("projectile " + std::to_string(spec[0]) + " seq=" + std::to_string(SpotAnimTypeList::get(spec[0])->seqId)
                  + " frames=" + std::to_string(seqFrames(SpotAnimTypeList::get(spec[0])->seqId)));
        }
        for (const auto& spec : TILE_SPOTANIMS) {
            int x = spec[1] * 128 + 64, y = spec[2] * 128 + 64;
            Ref<SpotAnim> spotAnim = jnew<SpotAnim>(spec[0], Player::plane, x, y, SceneGraph::getTileHeight(Player::plane, x, y) - spec[3], spec[4], client::loop);
            SceneGraph::spotanims->addTail(jnew<SpotAnimNode>(spotAnim));
            check("spotanim " + std::to_string(spec[0]) + " seq=" + std::to_string(SpotAnimTypeList::get(spec[0])->seqId)
                  + " frames=" + std::to_string(seqFrames(SpotAnimTypeList::get(spec[0])->seqId)));
        }
        for (const auto& spec : ENTITY_SPOTANIMS) {
            Ref<PathingEntity> e = spec[0] >= 0 ? Ref<PathingEntity>(NpcList::npcs[spec[0]]) : Ref<PathingEntity>(PlayerList::players[-spec[0] - 1]);
            int frames = seqFrames(SpotAnimTypeList::get(spec[1])->seqId);
            e->spotAnimId = spec[1];
            e->spotAnimStart = client::loop;
            e->spotAnimFrame = frames == 0 ? 0 : spec[2] % frames;
            e->spotAnimNextFrame = frames == 0 ? -1 : (spec[2] + 1) % frames;
            e->spotAnimDelayClock = 1;
            e->spotAnimY = spec[3];
            check("entity spotanim " + std::to_string(spec[1]) + " frames=" + std::to_string(frames));
        }

        if (game) {
            runGame(name, hd, images, pixels);
            continue;
        }
        for (int v = 0; v < (int)(sizeof VIEWS / sizeof VIEWS[0]); v++) {
            const int* view = VIEWS[v];
            int camX = view[0] * 128 + 64, camY = view[1] * 128 + 64;
            int camZ = SceneGraph::getTileHeight(0, camX, camY) - view[2];
            ScriptRunner::clearTileEntityCounts();
            ScriptRunner::addPlayersToScene(true);
            ScriptRunner::addNpcsToScene(true);
            ScriptRunner::addPlayersToScene(false);
            ScriptRunner::addNpcsToScene(false);
            client::loop += 3;
            Protocol::sceneDelta = 3;
            ScriptRunner::updateSceneProjectiles();
            ScriptRunner::updateSceneSpotAnims();
            if (hd) {
                ScriptRunner::calculateViewportBounds(W, 0, H, 0, true);
                int left = ScriptRunner::viewportLeft, top = ScriptRunner::viewportTop;
                int width = ScriptRunner::viewportWidth, height = ScriptRunner::viewportHeight;
                GlRaster::setClip(left, top, left + width, top + height);
                GlRenderer::setupPerspectiveView(left, top, width, height, width / 2 + left, top + height / 2, (float)view[3] * 0.17578125f,
                                                 (float)view[4] * 0.17578125f, ScriptRunner::viewportZoom, ScriptRunner::viewportZoom);
                GlRenderer::restoreLighting();
                GlRenderer::setDepthTestEnabled(true);
                GlRenderer::setFogEnabled(true);
                int fog = FogManager::updateAtmosphere(Protocol::sceneDelta, PlayerList::self->movementQueueY[0] >> 3, Preferences::brightness,
                                                        PlayerList::self->movementQueueX[0] >> 3);
                LightingManager::updateAllLightAnimations(client::loop, !Preferences::flickeringEffectsOn);
                GlRenderer::clearColorAndDepthBuffers(fog);
                MaterialManager::setCameraTransform(view[3], camY, camZ, camX, view[4]);
                GlRenderer::animationClock = client::loop;
                SceneGraph::setPlainTile(camX, camZ, camY, view[3], view[4], JArray<JArray<JArray<int8_t> > >(), ScriptRunner::roofGroupMaxHeight,
                                         ScriptRunner::roofGroupMinX, ScriptRunner::roofGroupMaxX, ScriptRunner::roofGroupMaxZ, ScriptRunner::roofGroupMinZ,
                                         1, (int8_t)1, camX >> 7, camY >> 7);
                LightingManager::resetActiveLights();
                MaterialManager::setCameraTransform(0, 0, 0, 0, 0);
                ScriptRunner::clearSceneScenery();
                readPixels(pixels);
            } else {
                SoftwareRaster::setClip(0, 0, W, H);
                Rasteriser::prepare();
                SoftwareRaster::fillRect(0, 0, W, H, 0);
                SceneGraph::setPlainTile(camX, camZ, camY, view[3], view[4], JArray<JArray<JArray<int8_t> > >(), ScriptRunner::roofGroupMaxHeight,
                                         ScriptRunner::roofGroupMinX, ScriptRunner::roofGroupMaxX, ScriptRunner::roofGroupMaxZ, ScriptRunner::roofGroupMinZ,
                                         1, (int8_t)1, camX >> 7, camY >> 7);
                ScriptRunner::clearSceneScenery();
            }
            textureProvider->resetAnimatedTextures(Protocol::sceneDelta);
            uint64_t h = FNV0;
            for (int i = 0; i < pixels.length(); i++) h = fnv(h, pixels[i]);
            check("view " + std::to_string(v) + " cam=" + std::to_string(camX) + "," + std::to_string(camY) + "," + std::to_string(camZ)
                  + " pitch=" + std::to_string(view[3]) + " yaw=" + std::to_string(view[4]) + " pixels=" + std::to_string((long long)h));
            if (!images.empty()) writePpm(images + "/" + (hd ? "hd-" : "") + name + "-view" + std::to_string(v) + ".ppm", pixels);
        }
    }

    std::string extra;
    if (std::getline(golden, extra) && !extra.empty()) {
        failures++;
        std::printf("golden file has more lines than the test produced\n");
    }
    std::printf("%d lines, %d differ\n", lineNo, failures);
    return failures == 0 ? 0 : 1;
}

} // namespace

int main(int argc, char** argv) {
    int code;
    try {
        code = run(argc, argv);
    } catch (const jvm::Throwable& t) {
        std::printf("FATAL: %s\n", t.what());
        code = 1;
    }
    // Leave as the client does (platform::exit): a JVM runs no static destructors, and the GL caches'
    // finalizers would otherwise run after the lists they report to are gone
    std::fflush(stdout);
    jvm::runBeforeQuickExit();
    std::_Exit(code);
}
