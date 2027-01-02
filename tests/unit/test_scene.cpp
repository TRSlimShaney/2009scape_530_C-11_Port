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
#include <set>
#include <array>
#include <algorithm>
#include <cstdint>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <limits>
#include <vector>

#include "client/Archives.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/QuickExit.h"
#include "../support/TheClient.h"
#include "../support/OriginalNames.h"
#include "core/Errors.h"
#include "client/GameLoop.h"
#include "cache/DiskCache.h"
#include "cache/Js5.h"
#include "cache/Js5Index.h"
#include "config/Animation.h"
#include "config/BasTypeList.h"
#include "config/ConsoleProfile.h"
#include "graphics/PartPoser.h"
#include "config/FloTypeList.h"
#include "config/FluTypeList.h"
#include "config/GlobalConfig.h"
#include "config/IdkType.h"
#include "config/IdkTypeList.h"
#include "config/LightTypeList.h"
#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "config/NpcType.h"
#include "config/NpcTypeList.h"
#include "config/SpotAnimType.h"
#include "core/Buffer.h"
#include "core/Text.h"
#include "core/LocalizedText.h"
#include "core/Packet.h"
#include "graphics/AnimFrameset.h"
#include "graphics/Atmosphere.h"
#include "graphics/Fonts.h"
#include "graphics/GlRaster.h"
#include "graphics/Textures.h"
#include "net/Connection.h"
#include "net/HostName.h"
#include "net/LoginManager.h"
#include "net/Protocol.h"
#include "net/ServerPackets.h"
#include "net/WorldList.h"
#include "ui/Cheat.h"
#include "ui/Cross.h"
#include "ui/Keyboard.h"
#include "ui/HeldItem.h"
#include "ui/MenuActions.h"
#include "ui/MiniMenu.h"
#include "ui/Selection.h"
#include "ui/Mouse.h"
#include "world/Camera.h"
#include "world/CharacterShadow.h"
#include "world/CollisionMap.h"
#include "world/Crowd.h"
#include "world/Effects.h"
#include "world/Equipment.h"
#include "world/GroundItems.h"
#include "world/Lights.h"
#include "world/LocChanges.h"
#include "world/MapLoader.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/Occlusion.h"
#include "world/Player.h"
#include "world/MapLocs.h"
#include "world/PlayerAppearance.h"
#include "world/NpcLimit.h"
#include "world/PlayerLimit.h"
#include "world/PlayerList.h"
#include "world/PlayerSight.h"
#include "core/ColorUtils.h"
#include "graphics/ChipFiller.h"
#include "graphics/TriangleList.h"
#include "world/Roofs.h"
#include "world/SceneRenderer.h"
#include "world/ShadowMap.h"
#include "platform/Smaa.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlRenderer.h"
#include "graphics/Materials.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "graphics/SoftwareModel.h"
#include "graphics/Sprites.h"
#include "platform/OpenGL.h"

#define SDL_MAIN_HANDLED
#define NOMINMAX
#include <SDL.h>
#include "../support/Damage.h"
#include "audio/AudioChannel.h"
#include "audio/MidiPcmStream.h"
#include "audio/MidiPlayer.h"
#include "audio/MixerPcmStream.h"
#include "audio/MusicPlayer.h"
#include "cache/Js5NetQueue.h"
#include "client/GameShell.h"
#include "config/BasType.h"
#include "graphics/Model.h"
#include "config/CursorTypeList.h"
#include "config/EnumTypeList.h"
#include "config/Inv.h"
#include "config/InvTypeList.h"
#include "config/MsiTypeList.h"
#include "config/ObjTypeList.h"
#include "config/ParamTypeList.h"
#include "config/PlayerSkillXpTable.h"
#include "config/Preferences.h"
#include "config/QuickChatCatTypeList.h"
#include "config/QuickChatPhraseTypeList.h"
#include "config/SeqType.h"
#include "config/SeqTypeList.h"
#include "config/SpotAnimTypeList.h"
#include "config/StructTypeList.h"
#include "config/VarbitTypeList.h"
#include "config/VarcDomain.h"
#include "config/VarpDomain.h"
#include "config/VarpTypeList.h"
#include "core/HuffmanCodec.h"
#include "core/MonotonicClock.h"
#include "core/Timer.h"
#include "graphics/FrameBuffer.h"
#include "graphics/Rasteriser.h"
#include "graphics/SoftwareFont.h"
#include "graphics/SoftwareRaster.h"
#include "core/MathUtils.h"
#include "graphics/ModelPool.h"
#include "graphics/SimpleModel.h"
#include "graphics/SimpleModels.h"
#include "cache/MediaFiles.h"
#include "graphics/RawModel.h"
#include "graphics/SoftwareSprite.h"
#include "ui/LayerParts.h"
#include "graphics/KeptArea.h"
#include "net/ReflectionCheck.h"
#include "ui/InterfaceDrawing.h"
#include "script/ClientScript.h"
#include "script/ClientScriptList.h"
#include "script/HookRequest.h"
#include "ui/Chat.h"
#include "ui/ClanChat.h"
#include "ui/Component.h"
#include "ui/OpenInterfaces.h"
#include "ui/FriendsList.h"
#include "ui/IgnoreList.h"
#include "ui/InterfaceList.h"
#include "ui/MapList.h"
#include "ui/MiniMap.h"
#include "ui/MiniMapPicture.h"
#include "ui/MouseRecorder.h"
#include "ui/StockMarketManager.h"
#include "ui/WorldMap.h"
#include "ui/WorldMapTiles.h"
#include "world/PathFinder.h"
#include "world/PathingEntity.h"
#include "world/LocModels.h"
#include "world/Tile.h"
#include "client/Caches.h"
#include "client/MemoryMeter.h"
#include "world/NearModels.h"
#include "world/SceneGraph.h"
#include "world/Terrain.h"
#include "../support/JavaText.h"
#include "platform/Net.h"
#include "ui/GameView.h"
#include "ui/InterfaceLayout.h"
#include "ui/InterfaceInput.h"
#include "ui/InterfaceAnimation.h"
#include "ui/ScreenAreas.h"
#include "world/User.h"
#include "graphics/ModelPicks.h"


using namespace rt4;

namespace {

DiskCache diskCache;

Borrowed<Js5> js5(int archive) { return diskCache.archive(archive); }
int cacheDamageRarity = 0;  // at the most one of so many groups; 0: none

const uint64_t FNV0 = 0xcbf29ce484222325ULL;

uint64_t fnv(uint64_t h, int64_t v) {
    for (int i = 0; i < 8; i++) {
        h ^= ((uint64_t)v >> (8 * i)) & 0xFF;
        h *= 0x100000001b3ULL;
    }
    return h;
}

template <typename T>
std::string hash3(const LevelGrids<T>& a) {
    uint64_t h = FNV0;
    for (int i = 0; i < a.levels(); i++)
        for (int j = 0; j < a[i].width(); j++)
            for (int k = 0; k < a[i].length(); k++) h = fnv(h, a.at(i, j, k));
    return std::to_string((long long)h);
}

std::string hashGround(const Terrain& terrain, uint8_t (GroundLevel::*of)[GroundLevel::SIZE][GroundLevel::SIZE]) {
    uint64_t h = FNV0;
    for (const auto& level : terrain.levels)
        for (const auto& row : (*level).*of)
            for (const uint8_t id : row) h = fnv(h, (int8_t)id);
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
        Ref<PathingEntity> e = spec[0] >= 0 ? Ref<PathingEntity>(theClient().npcs.npcs[spec[0]]) : Ref<PathingEntity>(theClient().players.players[-spec[0] - 1]);
        e->chatMessage = javaText(OVERHEAD_TEXT[i]);
        e->chatColor = spec[1];
        e->chatEffect = spec[2];
        e->chatLoops = spec[3];
        if (spec[4] != -1) e->addHit(theClient(), spec[4], spec[5]);
        if (spec[6] != -1) {
            e->hitpointsBarVisibleUntil = theClient().cycle + 300;
            e->hitpointsBar = spec[6];
        }
    }
}

void fillInventory() {
    Ref<Component> component = theClient().interfaces.getComponent(149 << 16);
    for (int i = 0; i < component->items->objTypes.length(); i++) {
        component->items.edit().objTypes[i] = 0;
        component->items.edit().objCounts[i] = 0;
    }
    theClient().inventories.empty(93);
    for (int slot = 0; slot < (int)(sizeof INVENTORY / sizeof INVENTORY[0]) / 2; slot++) {
        component->items.edit().objTypes[slot] = INVENTORY[slot * 2] + 1;
        component->items.edit().objCounts[slot] = INVENTORY[slot * 2 + 1];
        theClient().inventories.set(93, slot, INVENTORY[slot * 2], INVENTORY[slot * 2 + 1]);
    }
    theClient().interfaces.redraw(*component);
    theClient().interfaces.redrawOlder();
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
    for (int id = 0; id < theClient().idkTypes.count; id++) {
        Ref<IdkType> t = theClient().idkTypes.get(id);
        if (t != nullptr && t->feature == feature && !t->disable && variant-- == 0) return id;
    }
    return -1;
}

Buffer appearance(const int* spec, const std::vector<int>& items) {
    bool female = spec[4] == 1;
    Buffer b(100);
    b.p1(female ? 1 : 0);
    b.p1(255);
    b.p1(255);
    if (spec[6] != -1) {
        b.p2(65535);
        b.p2(spec[6]);
        b.p1(0);
    } else {
        for (int slot = 0; slot < 12; slot++) {
            int obj = -1;
            for (size_t i = 0; i < items.size(); i += 2)
                if (items[i] == slot) obj = items[i + 1];
            if (obj != -1) {
                int index = 0;
                while (theClient().equipment.objIds[index] != obj) index++;
                b.p2(32768 + index);
                continue;
            }
            int kit = -1;
            for (int k = 0; k < 7; k++) {
                if (PlayerAppearance::FEATURE_PARTS[k] == slot) {
                    kit = identikit((female ? PlayerAppearance::FEMALE_FEATURES : PlayerAppearance::MALE_FEATURES)[k], spec[5]);
                }
            }
            if (kit == -1) b.p1(0);
            else b.p2(256 + kit);
        }
    }
    for (int i = 0; i < 5; i++) b.p1((spec[5] * 3 + i) % 4);
    b.p2(PLAYER_BAS);
    b.p8(5000000LL + spec[0]);
    b.p1(3);
    b.p1(3);
    b.p1(255);
    b.p1(0);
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
void initGl(Js5& a8, Js5& a13) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) throw Error(std::string("SDL_Init: ") + SDL_GetError());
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
    if (!window) throw Error(std::string("SDL_CreateWindow: ") + SDL_GetError());
    SDL_GLContext context = SDL_GL_CreateContext(window);
    if (!context || SDL_GL_MakeCurrent(window, context) != 0) throw Error(std::string("GL context: ") + SDL_GetError());
    platform::OpenGl::load();

    GLuint fbo, color, depth;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glGenRenderbuffers(1, &color);
    glBindRenderbuffer(GL_RENDERBUFFER, color);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, W, H);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, color);
    glGenRenderbuffers(1, &depth);
    glBindRenderbuffer(GL_RENDERBUFFER, depth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, W, H);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) throw Error("framebuffer incomplete");

    glLineWidth(1.0f);
    theClient().gl.enabled = true;
    theClient().gl.canvasWidth = W;
    theClient().gl.canvasHeight = H;
    if (!theClient().gl.checkContext()) throw Error("checkContext");
    theClient().gl.createTextures();
    theClient().gl.initState();
    glClear(GL_COLOR_BUFFER_BIT);
    theClient().rasteriser.sortsByQuicksort = true;
    theClient().shadowMap.setup();
    theClient().sprites.init(a8);
    theClient().fonts.init(a8);
    theClient().fonts.load(a8, a13);
    theClient().sprites.load(a8);
    theClient().materials.prepareNoise();
}

void readPixels(Array<int>& pixels) {
    glFinish();
    std::vector<uint32_t> buf((size_t)W * H);
    glReadPixels(0, 0, W, H, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, buf.data());
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) pixels[y * W + x] = (int)(buf[(size_t)(H - 1 - y) * W + x] & 0xFFFFFF);
}

// SceneOracle.clearCaches
void clearCaches() {
    theClient().floTypes.clear();
    theClient().fluTypes.clear();
    theClient().idkTypes.clear();
    theClient().locTypes.clear();
    theClient().npcTypes.clear();
    theClient().objTypes.clear();
    theClient().seqTypes.clear();
    theClient().spotAnimTypes.clear();
    theClient().varbitTypes.clear();
    theClient().varpTypes.clear();
    theClient().basTypes.clear();
    theClient().lightTypes.clear();
    theClient().playerModels.clear();
    theClient().characterShadow.clear();
}

int seqFrames(int seqId) {
    if (seqId == -1) return 0;
    Ref<SeqType> seq = theClient().seqTypes.get(seqId);
    return seq->frames.empty() ? 0 : seq->frames.length();
}

std::ifstream golden;
int lineNo = 0, failures = 0;

void check(const std::string& line) {
    if (!golden.is_open()) return;
    std::string want;
    lineNo++;
    if (!std::getline(golden, want)) want = "<end of golden file>";
    if (!want.empty() && want.back() == '\r') want.pop_back();
    if (line != want) {
        failures++;
        std::printf("line %d differs\n  java: %s\n  c++:  %s\n", lineNo, want.c_str(), line.c_str());
    }
}

void writePpm(const std::string& path, const Array<int>& px) {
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
    rt4::seedRandomDouble(iface);
    theClient().interfaces.topLevelInterface = -1;
    theClient().interfaces.openInterfaces.clear();
    theClient().interfaces.reset();
    theClient().interfaces.topLevelInterface = iface;
    InterfaceLayout::fitAll(theClient(), false);
    theClient().screenAreas.redrawAll();
    theClient().interfaces.runOnLoadScripts(iface);
    const int* slots = iface == 548 ? FIXED_SLOTS : RESIZABLE_SLOTS;
    for (int i = 0; i < (int)(sizeof GAME_SUBS / sizeof GAME_SUBS[0]); i++) theClient().interfaces.open(GAME_SUBS[i], iface << 16 | slots[i], 1);
    theClient().interfaces.open(CHAT, 752 << 16 | CHAT_SLOT, 1);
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
    theClient().cycle += 3;
    theClient().gameLoop.undrawnCycles = 3;
    theClient().camera.yaw = yaw;
    theClient().camera.pitch = pitch;
    theClient().interfaceInput.update();
    theClient().interfaceInput.runScripts();
}

// GameLoop.draw's draw, up to the menu
void renderFrame(bool hd) {
    InterfaceAnimation::update(theClient(), theClient().interfaces.topLevelInterface);
    theClient().screenAreas.redrawAll();
    theClient().screenAreas.changeAll();
    if (hd) theClient().glRaster.clear();
    else theClient().raster.clear();
    theClient().interfaceDrawing.draw();
    if (hd) theClient().glRaster.resetClip();
    else theClient().raster.resetClip();
}

// Java's "" + s for a Text
std::string jstr(const Text& s) { return s == nullptr ? std::string("null") : std::string(s.toUtf8()); }

uint64_t hashPixels(bool hd, Array<int>& pixels) {
    if (hd) readPixels(pixels);
    uint64_t h = FNV0;
    for (int i = 0; i < pixels.length(); i++) h = fnv(h, pixels[i]);
    return h;
}

// ---- Protocol: server packets read by Protocol.loop over an in-memory socket ----

// the bytes the server has sent so far; reads take what has arrived
struct Server {
    std::vector<int8_t> data;
    size_t pos = 0;
    bool broken = false;  // the stream's "drop": the next available() throws, once
    std::vector<std::shared_ptr<std::string> > sent;  // by each connection the client has made, in order, in this cycle

    void append(const std::vector<int8_t>& b) { data.insert(data.end(), b.begin(), b.end()); }
    int available() const { return (int)(data.size() - pos); }
};

struct ServerSocket : public platform::Socket {
    explicit ServerSocket(Server& server) : server(server), sent(std::make_shared<std::string>()) { server.sent.push_back(sent); }

    int available() override {
        if (server.broken) {
            server.broken = false;
            throw IoError("dropped");
        }
        return server.available();
    }

    int receive(int8_t* to, int length) override {
        const int n = std::min(length, server.available());
        std::copy(server.data.begin() + server.pos, server.data.begin() + server.pos + n, to);
        server.pos += n;
        return n;
    }

    void send(const int8_t* from, int length) override {
        for (int i = 0; i < length; i++) {
            char hex[3];
            std::snprintf(hex, sizeof hex, "%02x", from[i] & 0xFF);
            *sent += hex;
        }
    }

    bool sendsAtOnce() const override { return true; }

    Server& server;
    const std::shared_ptr<std::string> sent;
};

// What the client asks the internet for (from the stream's "signlink" on) is there in the next cycle:
// a connection to the server, the name "oracle.example" of any computer, a page in the browser. Each is
// noted, with the numbers that the oracle's requests have.
struct TestNetwork : public platform::Network {
    explicit TestNetwork(Server& server) : server(server) {}

    void start(const std::function<void()>& job) override { jobs.push_back(job); }

    std::unique_ptr<platform::Socket> connect(const std::string& host, int port) override {
        note("1:0:" + std::to_string(port), host);
        return std::unique_ptr<platform::Socket>(new ServerSocket(server));
    }

    std::string hostName(int address) override {
        note("3:0:" + std::to_string(address), "");
        return "oracle.example";
    }

    void openBrowser(const std::string& url) override {
        opening = url;
        start([this, url] {
            note("16:0:0", url);
            opening.clear();
        });
    }

    void note(const std::string& what, const std::string& name) { noted += " " + what + ":" + (name.empty() ? "-" : name); }

    std::string answer() {
        noted.clear();
        std::vector<std::function<void()> > now;
        now.swap(jobs);
        for (const std::function<void()>& job : now) job();
        // (the reflection checks of the last cycle, which Protocol.loop answers in this one)
        for (const ReflectionCheck::Check& check : theClient().reflectionCheck.all) {
            for (const ReflectionCheck::Question& question : check.questions) {
                if (question.answer == ReflectionCheck::NO_FIELD) note("9:0:0", question.member);
                if (question.answer == ReflectionCheck::NO_METHOD) note("8:0:0", question.member);
            }
        }
        return noted.empty() ? " none" : noted;
    }

    Server& server;
    std::vector<std::function<void()> > jobs;
    std::string noted, opening;
};

int64_t strHash(const Text& s) {
    if (s == nullptr) return -1LL;
    uint64_t h = FNV0;
    for (int i = 0; i < s.length(); i++) h = fnv(h, s.charAt(i));
    return (int64_t)h;
}

std::string inv(int id) {
    std::string b;
    for (int slot = 0; slot < 28; slot++) {
        int type = theClient().inventories.getItemType(id, slot);
        if (type != -1) b += " " + std::to_string(slot) + ":" + std::to_string(type) + "x" + std::to_string(theClient().inventories.getItemCount(id, slot));
    }
    return b;
}

std::string sll(uint64_t h) { return std::to_string((long long)h); }
std::string sbool(bool b) { return b ? "true" : "false"; }

// tile, position, queue, angle, animations, facing, last hit, health bar, chat, forced move, slot anims
std::string entity(const Ref<PathingEntity>& e) {
    std::string b = std::to_string(e->steps[0].x) + "," + std::to_string(e->steps[0].y) + "," + std::to_string(e->xFine) + ","
                    + std::to_string(e->yFine) + ",q" + std::to_string(e->stepCount) + ",a" + std::to_string(e->currentAngle) + "/"
                    + std::to_string(e->targetAngle) + ",s" + std::to_string(e->action.id) + "/" + std::to_string(e->movement.id) + "/"
                    + std::to_string(e->spot.id) + ",f" + std::to_string(e->faceEntity) + "/" + std::to_string(e->faceX) + "/"
                    + std::to_string(e->faceY) + ",h" + std::to_string(e->hits[0].damage) + "/" + std::to_string(e->hits[0].type) + "/"
                    + std::to_string(e->hitpointsBar) + ",c" + jstr(e->chatMessage) + ",m" + std::to_string(e->forced.toX) + "/"
                    + std::to_string(e->forced.end);
    int slots = 0;
    for (const Animation& part : e->parts) slots += part.id + 1;
    return b + ",sl" + std::to_string(slots);
}

void printProtocolState() {
    uint64_t varp = FNV0, varc = FNV0, varcstr = FNV0, stats = FNV0;
    for (int i = 0; i < theClient().varps.varp.length(); i++) varp = fnv(varp, theClient().varps.varp[i]);
    for (int i = 0; i < theClient().varcs.varcs.length(); i++) varc = fnv(varc, theClient().varcs.varcs[i]);
    for (int i = 0; i < theClient().varcs.varcstrs.length(); i++) varcstr = fnv(varcstr, strHash(theClient().varcs.varcstrs[i]));
    for (int i = 0; i < 25; i++) {
        stats = fnv(stats, theClient().skills.experience[i]);
        stats = fnv(stats, theClient().skills.boostedLevels[i]);
        stats = fnv(stats, theClient().skills.baseLevels[i]);
    }
    check("  vars varp=" + sll(varp) + " varc=" + sll(varc) + " varcstr=" + sll(varcstr) + " stats=" + sll(stats) + " run=" + std::to_string(theClient().user.runEnergy)
          + " weight=" + std::to_string(theClient().user.weight) + " reboot=" + std::to_string(theClient().user.rebootTimer) + " verify=" + std::to_string(theClient().protocol.verifyId));
    std::string chat = "  chat size=" + std::to_string(theClient().chat.size) + " filters=" + std::to_string(theClient().chat.publicFilter) + "," + std::to_string(theClient().chat.privateFilter)
                       + "," + std::to_string(theClient().chat.tradeFilter);
    for (int i = 0; i < 6; i++)
        chat += " [" + std::to_string(theClient().chat.types[i]) + "|" + jstr(theClient().chat.names[i]) + "|" + jstr(theClient().chat.clans[i]) + "|" + jstr(theClient().chat.messages[i]) + "]";
    check(chat);
    check("  inv 93" + inv(93) + " 94" + inv(94));
    std::string ui = "  ui top=" + std::to_string(theClient().interfaces.topLevelInterface) + " walk=" + jstr(theClient().miniMenu.walkText) + " opt2=" + jstr(theClient().user.options[1])
                     + " minimap=" + std::to_string(theClient().miniMap.state);
    const rt4::HintArrow& arrow = theClient().miniMap.arrows[0];
    ui += " hint=" + (arrow.kind == rt4::HintArrow::NONE ? std::string("none") : std::to_string(arrow.kind) + "," + std::to_string(arrow.target) + ","
                                                                    + std::to_string(arrow.sprite) + "," + std::to_string(arrow.model));
    for (int k = 1; k <= 5; k++) {
        Ref<Component> c = theClient().interfaces.getComponent(241 << 16 | k);
        char color[16];
        std::snprintf(color, sizeof color, "%x", (unsigned)c->color);
        ui += " 241:" + std::to_string(k) + "=" + sbool(c->hidden) + "," + std::to_string(c->model->kind) + ":" + std::to_string(c->model->id) + ","
              + std::to_string(c->model->seqId) + "," + std::to_string(c->x) + "," + std::to_string(c->y) + "," + color + "," + std::to_string(c->model->zoom)
              + "," + jstr(c->text);
    }
    check(ui);
    check("  camera type=" + std::to_string((int)theClient().camera.mode) + " yaw=" + std::to_string((int)theClient().camera.yaw) + " pitch="
          + std::to_string((int)theClient().camera.pitch) + " shake=" + sbool(theClient().camera.shakes[1].isOn) + "," + std::to_string(theClient().camera.shakes[1].random));
    std::string social = "  social state=" + std::to_string(theClient().friendsList.state) + " friends=" + std::to_string(theClient().friendsList.all.size());
    for (const FriendsList::Friend& one : theClient().friendsList.all)
        social += " " + jstr(one.name) + "/" + std::to_string(one.world) + "/" + std::to_string(one.rank) + "/" + sbool(one.sameGame);
    social += " ignores=" + std::to_string(theClient().ignoreList.all.size());
    for (const IgnoreList::Ignored& one : theClient().ignoreList.all) social += " " + jstr(one.name);
    social += " clan=" + jstr(theClient().clanChat.name) + "/" + jstr(theClient().clanChat.owner) + "/" + std::to_string(theClient().clanChat.members.size());
    for (const ClanChat::Member& one : theClient().clanChat.members) social += " " + jstr(one.name) + "/" + std::to_string(one.world) + "/" + std::to_string((int)one.rank);
    social += " ge0=" + sbool(theClient().stockMarket.offers[0] != nullptr);
    check(social);
    std::string world = "  world proj=" + std::to_string(theClient().effects.projectiles.size()) + " spot=" + std::to_string(theClient().effects.spots.size())
                        + " locreq=" + std::to_string(theClient().locChanges.all.size());
    for (int x = 16; x < 24; x++) {
        for (int y = 16; y < 24; y++) {
            const GroundItems::Items& items = theClient().groundItems.at(theClient().user.plane, x, y);
            if (items.empty()) continue;
            world += " obj@" + std::to_string(x) + "," + std::to_string(y);
            for (const Ref<GroundItem>& item : items) world += ":" + std::to_string(item->obj) + "x" + std::to_string(item->amount);
        }
    }
    // (after LOGOUT every slot is empty)
    world += " npc1=" + (theClient().npcs.npcs[1] == nullptr ? std::string("-") : std::to_string(theClient().npcs.npcs[1]->action.id)) + " npc2="
             + (theClient().npcs.npcs[2] == nullptr ? std::string("-") : std::to_string(theClient().npcs.npcs[2]->spot.id)) + " p1="
             + (theClient().players.players[1] == nullptr ? std::string("-") : std::to_string(theClient().players.players[1]->spot.id)) + " self=" + std::to_string(theClient().players.self->steps[0].x) + ","
             + std::to_string(theClient().players.self->steps[0].y) + "," + std::to_string(theClient().user.plane);
    check(world);
    std::string players = "  players size=" + std::to_string(theClient().players.size);
    for (int i = -1; i < theClient().players.size; i++) {
        int id = i < 0 ? 2047 : theClient().players.ids[i];
        Ref<Player> p = i < 0 ? theClient().players.self : theClient().players.players[id];
        players += " " + std::to_string(id) + ":" + jstr(p->username) + "," + std::to_string(p->appearance == nullptr ? 0 : p->appearance->getAppearanceHash(theClient()))
                   + "," + entity(p);
    }
    check(players);
    std::string npcs = "  npcs size=" + std::to_string(theClient().npcs.size);
    for (int i = 0; i < theClient().npcs.size; i++) {
        Ref<Npc> n = theClient().npcs.npcs[theClient().npcs.ids[i]];
        npcs += " " + std::to_string(theClient().npcs.ids[i]) + ":" + std::to_string(n->type->id) + "," + entity(n);
    }
    check(npcs);
}

std::vector<int8_t> hexBytes(const std::string& s) {
    std::vector<int8_t> b(s.size() / 2);
    for (size_t i = 0; i < b.size(); i++) b[i] = (int8_t)std::stoi(s.substr(i * 2, 2), nullptr, 16);
    return b;
}

// A login: LoginManager.startLogin with what the applet would have set. LoginManager.loop then
// opens the socket through the stand-in network, which answers in the next cycle. With hop, no
// world is chosen: LoginManager.loopAuto asks the world list server first.
void login(const std::string& user, const std::string& password, bool hop) {
    rt4::seedRandomDouble(532LL);  // the login keys and resetGameSessionState's camera drift
    theClient().advertSuppressed = true;
    theClient().user.worldId = hop ? -1 : 1;
    theClient().settings = "oracle";  // the applet's "settings" parameter
    // the game ports as client.init sets them for a live world (the stand-in ignores the port;
    // a login that times out switches to the other)
    theClient().gameServer.defaultPort = 43594;
    theClient().gameServer.alternatePort = 443;
    theClient().gameServer.port = theClient().gameServer.defaultPort;
    theClient().worldListServer.defaultPort = 43594;
    theClient().worldListServer.alternatePort = 443;
    theClient().worldListServer.port = theClient().worldListServer.defaultPort;
    theClient().login.startLogin(javaText(user), javaText(password), 0);
}

void startPlaying(Server& server) {
    setUpFrame(548);
    theClient().protocol.socket = makeOwned<Connection>(std::unique_ptr<platform::Socket>(new ServerSocket(server)));
    theClient().protocol.inboundBuffer.setKey(Array<int>{61, 72, 83, 94});
    theClient().protocol.inboundBuffer.offset = 0;
    theClient().protocol.opcode = -1;
    theClient().protocol.outboundBuffer.offset = 0;
    // the sound effects mixer as client.mainLoad sets it up, without an audio device
    theClient().soundStream = makeRef<MixerPcmStream>();
    // and the music player (MidiPlayer over a MidiPcmStream)
    theClient().musicStream = makeRef<MidiPcmStream>();
    theClient().midiPlayer.init(theClient().musicStream, theClient().archives.all[Archives::INSTRUMENTS], theClient().archives.all[Archives::SAMPLES], theClient().archives.all[Archives::SOUNDS]);
    // client.mainLoad's chat codec (public chat is Huffman coded)
    theClient().chatCodec = makeOwned<HuffmanCodec>(theClient().archives.all[Archives::BINARY]->fetchFile("huffman", ""));
    theClient().quickChatPhrases.init(theClient().archives.all[Archives::GLOBAL_PHRASES], theClient().archives.all[Archives::PHRASES]);
    theClient().quickChatCategories.init(theClient().archives.all[Archives::GLOBAL_PHRASES], theClient().archives.all[Archives::PHRASES]);
    // GameShell.run's frame timer, which rebuildMap resets
    theClient().timer.reset();
    // a JS5 connection that is down (client.js5NetQueue is never null in the client), and the
    // title song client.mainLoad looks up: LOGOUT returns to the title screen and plays it
    theClient().archives.netQueue = makeOwned<Js5NetQueue>();
    // the login's session reset (client.java's varc loop): -1 is "unset" to the scripts, and the
    // chatbox's key script takes typing only while varc 130 is -1
    for (int i = 0; i < theClient().varcs.varcs.length(); i++) theClient().varcs.varcs[i] = -1;
    theClient().musicPlayer.titleSong = theClient().archives.all[Archives::MUSIC]->getGroupId("scape main");
    theClient().state = Client::PLAYING;
}

// SceneOracle.runProtocol: the server's packets from tests/data/protocol530.txt
// (tools/java-oracle/protocol-stream.py), one cycle at a time: each cycle's packets arrive,
// Protocol.loop reads and applies them (and sends the client's own packets), then the screen is drawn
void runProtocol(bool hd, const std::string& images, Array<int>& pixels) {
    std::vector<std::string> lines;
    {
        std::ifstream in(diskCache.folder() + "/../../tests/data/protocol530.txt");
        if (!in) throw std::runtime_error("tests/data/protocol530.txt not found next to " + diskCache.folder());
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            lines.push_back(line);
        }
    }
    Server server;
    Server* const stream = &server;
    startPlaying(server);
    int c = -1;
    std::string label;
    std::vector<std::string> loginAs;
    std::vector<int> mouseAt;
    std::vector<int8_t> typed;
    std::vector<int8_t> pending;
    bool isNetworkWanted = false;
    bool drop = false;
    int stall = 0;
    int listen = 0;
    std::string listened;
    bool fetchWorlds = false;
    int fetched = 0;
    TestNetwork network(server);
    platform::Network* const internet = platform::network;
    std::string answered;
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
            const ServerPacket* const packet = ServerPackets::find(opcode);
            const int length = packet == nullptr ? 0 : packet->length;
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
            isNetworkWanted = true;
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
            if (isNetworkWanted) {
                platform::network = &network;
                isNetworkWanted = false;
            }
            const bool hasNetwork = platform::network == &network;
            if (hasNetwork) answered = network.answer();
            stream->broken = drop;
            drop = false;
            try {
                // client.mainLoop: a map the server asked for (game state 25) is built before the packets are read
                theClient().cycle++;
                if (listen > 0) {
                    // (listen: the audio thread mixes this much before the cycle)
                    uint64_t heard = FNV0;
                    for (int k = 0; k < listen; k++) {
                        Array<int> sound(441), chunk(441);
                        theClient().soundStream->read(sound, 0, 441);
                        theClient().musicStream->read(chunk, 0, 441);
                        for (int i = 0; i < chunk.length(); i++) heard = fnv(heard, chunk[i]);
                    }
                    listened = "  listen " + std::to_string(listen) + " music=" + sll(heard) + " playing=" + sbool(theClient().midiPlayer.isPlaying()) + " state=" + std::to_string(theClient().midiPlayer.state)
                               + " jingle=" + sbool(theClient().midiPlayer.jingle) + " song=" + std::to_string(theClient().musicPlayer.groupId);
                    listen = 0;
                }
                theClient().midiPlayer.update();
                if (!loginAs.empty()) {
                    std::vector<std::string> as;
                    as.swap(loginAs);  // (once, even if startLogin throws)
                    login(as[1], as[2], as.size() > 3 && as[3] == "hop");
                }
                if (!typed.empty()) {
                    // Keyboard.keyTyped for each character, Keyboard.keyPressed's typed entry for Enter
                    for (int8_t b : typed) {
                        if (b == '\n') theClient().keyboard.type(Keyboard::KEY_ENTER, -1);
                        else theClient().keyboard.type(-1, b & 0xFF);
                    }
                    typed.clear();
                }
                // client.mainLoop: the keys typed since the last cycle become readable
                theClient().keyboard.loop();
                if (!mouseAt.empty()) {
                    // the mouse as Mouse.loop leaves it for this cycle (and where the frame's
                    // menu is built); the click time is the cycle's second
                    theClient().mouse.lastMouseX = theClient().interfaceInput.mouseX = mouseAt[0];
                    theClient().mouse.lastMouseY = theClient().interfaceInput.mouseY = mouseAt[1];
                    theClient().mouse.pressedButton = mouseAt[2];
                    theClient().keyboard.pressedKeys[Keyboard::KEY_CTRL] = (mouseAt[4] & 1) != 0;
                    theClient().keyboard.pressedKeys[Keyboard::KEY_SHIFT] = (mouseAt[4] & 2) != 0;
                    if (mouseAt[3] != 0) {
                        theClient().mouse.clickButton = 1;
                        theClient().mouse.clickX = mouseAt[0];
                        theClient().mouse.clickY = mouseAt[1];
                        theClient().mouse.clickTime = 1000LL * c;
                    }
                    mouseAt.clear();
                }
                // (28: in HD the login screen's own map, after a logout)
                if (theClient().state == Client::LOADING_MAP || theClient().state == Client::LOADING_TITLE_MAP) theClient().mapLoader.update();
                // client.mainLoop on the login screen (its mainUpdate and the account creation
                // and auto-login steps are left out: they only run the login screen's interface)
                if (theClient().state == Client::TITLE) {
                    // the world switcher's script op, polled each cycle
                    if (fetchWorlds) fetched = theClient().worlds.fetch();
                    theClient().login.loopAuto();
                    theClient().login.loop();
                    // (stall: as many more cycles of the main loop with nothing new)
                    for (int k = 0; k < stall; k++) {
                        theClient().login.loopAuto();
                        theClient().login.loop();
                    }
                }
                if (theClient().state == Client::PLAYING) theClient().gameLoop.update();
                else if (theClient().state == Client::RECONNECTING) {
                    // client.mainLoop while the connection is lost: log in again
                    theClient().login.loop();
                    if (theClient().login.reply != -3) {
                        if (theClient().login.reply == 15) theClient().login.reconnect();
                        else if (theClient().login.reply != 2) theClient().login.processLogout();
                    }
                }
                // client.mainRedraw starts a song once its instruments are in; each call resolves
                // a few more of them, and the client redraws many times a tick, so call it until
                // the song starts (at most 100 times, as test_sound does)
                for (int k = 0; k < 100 && theClient().midiPlayer.state == MidiPlayer::LOADING; k++) if (theClient().midiPlayer.startIfLoaded()) break;
            } catch (const std::exception& t) {
                result = originalName(t);
            }
            theClient().mouse.clickButton = 0;  // a click lasts one cycle
            int read = before - stream->available();
            std::string sent;
            for (const std::shared_ptr<std::string>& one : server.sent) {
                sent += *one;
                one->clear();
            }
            try {
                // (client.mainRedraw draws the interfaces only when one is open: none is
                // between a login and the server's first IF_OPENTOP)
                if (theClient().interfaces.topLevelInterface != -1) renderFrame(hd);
            } catch (const std::exception& t) {
                result += "/" + std::string(originalName(t));
            }
            uint64_t h = hashPixels(hd, pixels);
            // one cycle (20 ms) of the mixed sound effects
            Array<int> samples(441);
            theClient().soundStream->read(samples, 0, samples.length());
            uint64_t audio = FNV0;
            for (int i = 0; i < samples.length(); i++) audio = fnv(audio, samples[i]);
            samples = Array<int>(441);
            theClient().musicStream->read(samples, 0, samples.length());
            uint64_t music = FNV0;
            for (int i = 0; i < samples.length(); i++) music = fnv(music, samples[i]);
            check("cycle " + std::to_string(c) + " " + label + " " + result + " read=" + std::to_string(read) + " left=" + std::to_string(stream->available())
                  + " sent=" + sent + " audio=" + sll(audio) + " music=" + sll(music) + " pixels=" + sll(h));
            if (!listened.empty()) {
                // (then: after the cycle's Protocol.loop)
                check(listened + " then playing=" + sbool(theClient().midiPlayer.isPlaying()) + " state=" + std::to_string(theClient().midiPlayer.state) + " jingle=" + sbool(theClient().midiPlayer.jingle));
                listened.clear();
            }
            if (stall > 0) {
                check("  stall " + std::to_string(stall) + " loops=" + std::to_string(theClient().login.loops) + " errors=" + std::to_string(theClient().login.errors)
                      + " port=" + std::to_string(theClient().gameServer.port) + " hop=" + std::to_string(theClient().login.hopLoops) + "," + std::to_string(theClient().login.hopErrors) + ","
                      + std::to_string(theClient().worldListServer.port));
                stall = 0;
            }
            check("  login state=" + std::to_string(theClient().state) + " step=" + std::to_string(theClient().login.step) + " reply=" + std::to_string(theClient().login.reply)
                  + " staff=" + std::to_string(theClient().login.staffModLevel) + " self=" + std::to_string(theClient().players.selfId) + " member=" + sbool(theClient().login.playerMember)
                  + "," + sbool(theClient().login.mapMembers) + " name=" + std::to_string(theClient().user.name37)
                  + " hop=" + std::to_string(theClient().login.hopTime) + " disallow=" + std::to_string(theClient().login.disallowResult));
            // the drag: the component and the slot under the mouse (MiniMenu.clickedInventoryIndex;
            // the slot picked up is InterfaceList.mouseOverInventoryObjectIndex, the deob swapped
            // the names), then the first and sixth objects of the inventory component (149:0)
            Ref<Component> dragged = theClient().heldItem.inventory;
            Ref<Component> inv = theClient().interfaces.getComponent(149 << 16);
            check("  drag "
                  + (dragged == nullptr ? std::string("-")
                                        : std::to_string(dragged->id) + ":" + std::to_string(theClient().heldItem.hoveredSlot) + ","
                                              + std::to_string(theClient().heldItem.cycles) + "," + sbool(theClient().heldItem.isMoved))
                  + " over=" + std::to_string(theClient().heldItem.hovered == nullptr ? -1 : theClient().heldItem.hovered->id) + ":"
                  + std::to_string(theClient().heldItem.slot) + " objs="
                  + (inv == nullptr || inv->items->objTypes.empty() ? std::string("-") : std::to_string(inv->items->objTypes[0]) + "," + std::to_string(inv->items->objTypes[5]))
                  + " cheat=" + sbool(theClient().seqTypes.applyTweening) + "," + sbool(theClient().cheats.shiftClick) + "," + sbool(theClient().cheats.qaOpTest) + ","
                  + std::to_string(theClient().pathFinder.collisionMaps[0]->flags.at(50, 50)));
            printProtocolState();
            if (hasNetwork) {
                const Ref<HostName> host = theClient().user.lastLogin;
                const bool isOpening = !network.opening.empty();
                check("  signlink answered=" + answered + " lastlog="
                      + (host == nullptr ? std::string("-") : std::to_string(host->address) + (host->isKnown() ? "/1/" + jstr(host->text()) : std::string("/0/null")))
                      + " settings=" + jstr(theClient().settings) + " url=" + (isOpening ? network.opening : std::string("null")) + " newtab=" + sbool(isOpening)
                      + " openurl=" + (isOpening ? "16/0" : "-") + " checks=" + std::to_string(theClient().reflectionCheck.all.size()));
            }
            if (fetchWorlds) {
                std::string w = "  worldlist fetch=" + std::to_string(fetched) + " step=" + std::to_string(theClient().worlds.step) + " loaded="
                                + sbool(theClient().worlds.loaded);
                if (theClient().worlds.loaded) {
                    w += " ids=" + std::to_string(theClient().worlds.minId) + "-" + std::to_string(theClient().worlds.maxId) + " checksum=" + std::to_string(theClient().worlds.checksum);
                    for (const World* world : theClient().worlds.sorted) {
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
    theClient().protocol.socket = nullptr;
    platform::network = internet;
    theClient().state = Client::TITLE;
    theClient().cheats.qaOpTest = false;  // typed in the cheat cycles; no command turns it off
}

// ---- SceneOracle's world map (interface 755): the map loads in steps as the client draws it, then
// is dragged, zoomed and panned ----

const int WORLD_MAP = 755;

// A component's position on screen: its own plus its layers', less their scroll
void screenPosition(Ref<Component> c, int& x, int& y) {
    x = 0;
    y = 0;
    for (; c != nullptr; c = c->layer == -1 ? nullptr : theClient().interfaces.getComponent(c->layer)) {
        x += c->x;
        y += c->y;
        if (c->layer != -1) {
            Ref<Component> parent = theClient().interfaces.getComponent(c->layer);
            x -= parent->scrollX;
            y -= parent->scrollY;
        }
    }
}

Ref<Component> worldMapComponent(int clientCode) {
    for (const Ref<Component>& c : theClient().interfaces.components[WORLD_MAP]) if (c != nullptr && c->clientCode == clientCode) return c;
    return nullptr;
}

// One cycle: the mouse, the components (dragging the map), Protocol.loop's zoom and scroll, then the draw
void worldMapFrame(const std::string& label, int mouseX, int mouseY, int pressed, int click, bool hd, const std::string& images, Array<int>& pixels) {
    std::string result = "ok";
    try {
        theClient().mouse.lastMouseX = theClient().interfaceInput.mouseX = mouseX;
        theClient().mouse.lastMouseY = theClient().interfaceInput.mouseY = mouseY;
        theClient().mouse.pressedButton = pressed;
        theClient().mouse.clickButton = click;
        theClient().mouse.clickX = mouseX;
        theClient().mouse.clickY = mouseY;
        updateFrame(WORLD_MAP, 0, 0);
        if (theClient().worldMap.component != nullptr) theClient().worldMap.update();
        renderFrame(hd);
    } catch (const std::exception& t) {
        result = originalName(t);
    }
    theClient().mouse.clickButton = 0;  // a click lasts one cycle
    int64_t h = hashPixels(hd, pixels);
    check("worldmap " + label + " " + result + " load=" + std::to_string(theClient().worldMap.loadPercentage) + " zoom=" + std::to_string((int)(theClient().worldMap.zoom * 1000.0F)) + ","
          + std::to_string((int)(theClient().worldMap.targetZoom * 1000.0F)) + " view=" + std::to_string(theClient().worldMap.viewX) + "," + std::to_string(theClient().worldMap.viewY)
          + " pan=" + std::to_string(theClient().worldMap.panX) + "," + std::to_string(theClient().worldMap.panY) + " viewport=" + std::to_string(theClient().worldMap.shownX) + ","
          + std::to_string(theClient().worldMap.shownY) + "," + std::to_string(theClient().worldMap.shownWidth) + "x" + std::to_string(theClient().worldMap.shownHeight)
          + " drag=" + std::to_string((int)theClient().interfaceInput.worldMapDrag) + " pulse=" + std::to_string(theClient().worldMap.highlightCount) + ","
          + std::to_string(theClient().worldMap.highlightTime) + " pixels=" + std::to_string(h));
    if (!images.empty()) writePpm(images + "/" + (hd ? "hd-" : "") + "worldmap-" + label + ".ppm", pixels);
}

// Not compared with Java (its glyphs differ by a few pixels; test_mapfont compares them): the
// loading steps the oracles skip, 70 to 100, make the eight fonts, and the map then draws its labels.
void runWorldMapFonts(bool hd, const std::string& images, Array<int>& pixels) {
    theClient().worldMap.highlightCount = 0;  // so that only the labels change the picture
    int64_t plain = 0, labelled = 0;
    std::string result = "ok";
    try {
        renderFrame(hd);
        plain = hashPixels(hd, pixels);
        theClient().worldMap.loadPercentage = 70;
        for (int f = 0; f < 10 && theClient().worldMap.loadPercentage < 100; f++) renderFrame(hd);
        renderFrame(hd);
        labelled = hashPixels(hd, pixels);
    } catch (const std::exception& t) {
        result = std::string(originalName(t)) + " " + t.what();
    }
    bool fonts = true;
    for (int i = 0; i < rt4::WorldMapFonts::COUNT; i++) fonts = fonts && theClient().worldMap.fonts.isLoaded(i);
    if (result != "ok" || !fonts || theClient().worldMap.loadPercentage != 100 || plain == labelled) {
        failures++;
        std::printf("world map fonts: %s load=%d fonts=%d labels %s\n", result.c_str(), theClient().worldMap.loadPercentage, fonts ? 1 : 0,
                    plain == labelled ? "not drawn" : "drawn");
    }
    if (!images.empty()) writePpm(images + "/" + (hd ? "hd-" : "") + "worldmap-labels.ppm", pixels);
}

void runWorldMap(bool hd, const std::string& images, Array<int>& pixels) {
    rt4::seedRandomDouble(WORLD_MAP);
    // WorldMap's static initializer tints the map by two random amounts, drawn before any seed
    // (Client::setUp): draw them again as it does, from the seeded random (SceneOracle stores them too)
    rt4::WorldMapTiles::pickTint(theClient());
    // (then WorldMap.load starts the view near the player, give or take 5)
    // let go of the keys the protocol's last cycles held: a ctrl-click on the map is a staff teleport
    theClient().keyboard.pressedKeys[Keyboard::KEY_CTRL] = false;
    theClient().keyboard.pressedKeys[Keyboard::KEY_SHIFT] = false;
    theClient().interfaces.topLevelInterface = -1;
    theClient().interfaces.openInterfaces.clear();
    theClient().interfaces.reset();
    theClient().interfaces.topLevelInterface = WORLD_MAP;
    InterfaceLayout::fitAll(theClient(), false);
    theClient().screenAreas.redrawAll();
    theClient().interfaces.runOnLoadScripts(WORLD_MAP);
    // client.mainLoad's map list, and the script op (5205) that picks the surface map
    theClient().maps.init(theClient().sprites.mapfunctions, theClient().archives.all[Archives::WORLD_MAPS]);
    theClient().worldMap.open("main");
    const rt4::MapInfo* map = theClient().worldMap.current;
    check("worldmap maps=" + std::to_string(theClient().maps.maps.size()) + " main=" + jstr(map->name) + " zoom=" + std::to_string(map->defaultZoom) + " display="
          + std::to_string(map->bounds.minX) + "," + std::to_string(map->bounds.minY) + "," + std::to_string(map->bounds.maxY) + "," + std::to_string(map->bounds.maxX)
          + " origin=" + std::to_string(map->startX) + "," + std::to_string(map->startY));
    Ref<Component> view = worldMapComponent(1400);
    int vx, vy;
    screenPosition(view, vx, vy);
    int cx = vx + view->width / 2, cy = vy + view->height / 2;
    // the loading bar, a step a frame, up to the labels
    for (int f = 0; f < 10 && theClient().worldMap.loadPercentage < 70; f++) worldMapFrame("load" + std::to_string(f), 0, 0, 0, 0, hd, images, pixels);
    // the fonts (70 to 100) are drawn by AWT in Java and by a TrueType face in C++, so they cannot
    // match: the oracles skip them, and with no font WorldMap.renderMapLabels draws no labels
    theClient().worldMap.loadPercentage = 100;
    check("worldmap loaded origin=" + std::to_string(theClient().worldMap.originX) + "," + std::to_string(theClient().worldMap.originY) + " size=" + std::to_string(theClient().worldMap.width) + "x"
          + std::to_string(theClient().worldMap.length) + " labels=" + std::to_string(theClient().worldMap.labels.size()) + " elements=" + std::to_string(theClient().worldMap.tiles->icons.size())
          + " colors=" + std::to_string(theClient().floTypes.capacity));
    worldMapFrame("map", 0, 0, 0, 0, hd, images, pixels);
    // a drag: clicked at the centre, moved 60 left and 40 up, moved on, let go
    worldMapFrame("press", cx, cy, 1, 1, hd, images, pixels);
    worldMapFrame("drag", cx - 60, cy - 40, 1, 0, hd, images, pixels);
    worldMapFrame("drag2", cx - 100, cy + 30, 1, 0, hd, images, pixels);
    worldMapFrame("release", cx - 100, cy + 30, 0, 0, hd, images, pixels);
    // the zoom buttons' script ops: zoom to 100% over a few frames
    theClient().worldMap.setZoomPercent(100);
    for (int f = 0; f < 4; f++) worldMapFrame("zoom" + std::to_string(f), 0, 0, 0, 0, hd, images, pixels);
    // pan to Lumbridge castle, and pulse the map icons of one function
    theClient().worldMap.panTo(3222, 3218);
    theClient().worldMap.highlight(1);
    for (int f = 0; f < 6; f++) worldMapFrame("pan" + std::to_string(f), 0, 0, 0, 0, hd, images, pixels);
    runWorldMapFonts(hd, images, pixels);
    theClient().mouse.pressedButton = 0;
    theClient().mouse.lastMouseX = theClient().mouse.lastMouseY = theClient().interfaceInput.mouseX = theClient().interfaceInput.mouseY = 0;
    theClient().worldMap.clear(false);
}

// SceneOracle.runGame
// ---- Damaged packets (--damage <seed> <sessions>) ----
// The packets of the recorded stream, some of them changed or made up, with the game going on and being drawn
// and clicked at meanwhile. Whatever they do, the client may log out, but nothing may get as far as the checks
// of RT4_CHECKED.

struct RecordedPacket { int opcode; std::vector<int8_t> bytes; };

std::vector<RecordedPacket> recordedPackets() {
    std::vector<RecordedPacket> packets;
    std::ifstream in(diskCache.folder() + "/../../tests/data/protocol530.txt");
    std::string word;
    while (in >> word) {
        if (word != "packet") continue;
        int opcode;
        in >> opcode;
        std::string rest;
        std::getline(in, rest);
        while (!rest.empty() && std::isspace((unsigned char)rest.back())) rest.pop_back();
        while (!rest.empty() && rest.front() == ' ') rest.erase(0, 1);
        packets.push_back({opcode, hexBytes(rest)});
    }
    return packets;
}

void receive(int opcode, const std::vector<int8_t>& bytes) {
    Packet& in = theClient().protocol.inboundBuffer;
    std::copy(bytes.begin(), bytes.end(), in.data.begin());
    in.offset = 0;
    theClient().protocol.opcode = opcode;
    theClient().protocol.length = (int)bytes.size();
    ServerPackets::find(opcode)->read(theClient(), in, theClient().protocol.length);
    theClient().protocol.opcode = -1;
}

void initLists(const Borrowed<Js5>* a) {
    theClient().paramTypes.init(a[2]);
    theClient().floTypes.init(a[2]);
    theClient().fluTypes.init(a[2]);
    theClient().idkTypes.init(a[7], a[2]);
    theClient().locTypes.init(a[16], a[7]);
    theClient().npcTypes.init(a[7], a[18]);
    theClient().objTypes.init(a[19], theClient().fonts.p11FullSoftware, a[7]);
    theClient().structTypes.init(a[2]);
    theClient().seqTypes.init(a[1], a[20], a[0]);
    theClient().basTypes.init(a[2]);
    theClient().spotAnimTypes.init(a[7], a[21]);
    theClient().varbitTypes.init(a[22]);
    theClient().varpTypes.init(a[2]);
    theClient().interfaces.init(a[13], a[8], a[3], a[7]);
    theClient().invTypes.init(a[2]);
    theClient().enumTypes.init(a[17]);
    theClient().lightTypes.init(a[2]);
    theClient().cursorTypes.init(a[2], a[8]);
    theClient().msiTypes.init(a[2], a[8]);
}

// Archives in which some groups are damaged, instead of those there were
void damageCache(int64_t seed) {
    Borrowed<Js5> a[29];
    for (int i = 0; i <= 28; i++) a[i] = diskCache.archive<DamagedProvider>(i, seed, cacheDamageRarity << seed % 6);  // (the rarer, the further)
    for (int i = 0; i < Archives::COUNT; i++) theClient().archives.all[i] = a[i];
    clearCaches();
    theClient().scripts.scripts.clear();
    theClient().paramTypes.clear();
    theClient().structTypes.clear();
    theClient().invTypes.clear();
    theClient().enumTypes.clear();
    theClient().cursorTypes.clear();
    theClient().msiTypes.clear();
    theClient().quickChatPhrases.clear();
    theClient().quickChatCategories.clear();
    theClient().rasteriser.textures = makeOwned<Textures>(theClient(), a[9], a[26], a[8], 20, !theClient().preferences.highDetailTextures);
    initLists(a);
}

int runDamage(int64_t seed, int sessions, bool hd) {
    const std::vector<RecordedPacket> recorded = recordedPackets();
    std::vector<int8_t> map;
    std::vector<int> opcodes;
    for (int opcode = 0; opcode < 256; opcode++) if (ServerPackets::find(opcode) != nullptr) opcodes.push_back(opcode);
    for (const RecordedPacket& packet : recorded) if (packet.opcode == 162) map = packet.bytes;
    int logouts = 0, received = 0;
    std::map<std::string, int> errors;
    for (int session = 0; session < sessions; session++) {
        Random random(seed + session);
        const int rarity = 8 << random.nextInt(4);  // the rarer the damage, the further a session comes
        Server server;
        const std::string name = "session " + std::to_string(seed + session);
        std::string at = "map";
        const auto isPlaying = [] { return theClient().state == Client::PLAYING || theClient().state == Client::LOADING_MAP; };
        // A try as the client has it around each cycle and each frame
        const auto guarded = [&](const std::function<void()>& job) {
            const int missed = missedChecks();
            try {
                job();
            } catch (const Error& error) {
                errors[at + ": " + error.what()]++;
                theClient().state = Client::TITLE;
            } catch (const std::exception& error) {  // gets past where the client catches errors
                noteMissedCheck();
                std::printf("NOT AN ERROR: %s\n", error.what());
                theClient().state = Client::TITLE;
            }
            if (missedChecks() != missed) {
                failures++;
                std::printf("MISSED %s, %s\n", name.c_str(), at.c_str());
            }
        };
        if (session > 0) guarded([] { theClient().login.processLogout(); });
        guarded([&] {
            if (cacheDamageRarity > 0) damageCache(seed + session);
            startPlaying(server);
            theClient().protocol.reset();  // the time since the server last said something, too
            theClient().players.selfId = 1;
            theClient().players.size = theClient().npcs.size = 0;  // those the recording starts with
            for (int n = 0; n < (int)(sizeof PLAYERS / sizeof PLAYERS[0]); n++) {
                const int* const spec = PLAYERS[n];
                const Ref<Player> player = theClient().players.players[spec[0]] = makeRef<Player>();
                if (spec[0] == 2047) theClient().players.self = player;
                else theClient().players.ids[theClient().players.size++] = spec[0];
                Buffer look = appearance(spec, PLAYER_ITEMS[n]);
                player->decodeAppearance(theClient(), look);
            }
            for (int n = 0; n < (int)(sizeof NPCS / sizeof NPCS[0]); n++) {
                theClient().npcs.npcs[n] = makeRef<Npc>();
                theClient().npcs.npcs[n]->setType(theClient().npcTypes.get(NPCS[n][0]));
                theClient().npcs.ids[theClient().npcs.size++] = n;
            }
            receive(162, map);
        });
        const auto cycle = [&] {
            theClient().cycle++;
            if (hd) theClient().glCleaner.process();
            theClient().gameLoop.undrawnCycles = 1;
            guarded([] {
                for (int i = 0; i < 50 && theClient().state == Client::LOADING_MAP; i++) theClient().mapLoader.update();
                if (theClient().state == Client::PLAYING) theClient().gameLoop.update();
            });
            theClient().mouse.clickButton = 0;
            theClient().protocol.outboundBuffer.offset = 0;
        };
        cycle();
        if (!isPlaying()) std::printf("DEAD %s: state %d\n", name.c_str(), (int)theClient().state);
        const int before = received;
        for (const RecordedPacket& packet : recorded) {
            if (!isPlaying()) break;
            const auto send = [&](int opcode, const std::vector<int8_t>& bytes, const char* how) {
                if (!isPlaying()) return;
                at = std::string(how) + " " + std::to_string(opcode);
                received++;
                guarded([&] { receive(opcode, bytes); });
            };
            if (packet.opcode == 86) continue;  // logs out
            std::vector<int8_t> bytes = packet.bytes;
            const int kind = random.nextInt(rarity);
            if (kind == 0) damage(bytes.data(), (int)bytes.size(), random);
            send(packet.opcode, bytes, kind == 0 ? "damaged" : "good");
            if (kind == 1) {
                const int opcode = opcodes[(size_t)random.nextInt((int)opcodes.size())], length = ServerPackets::find(opcode)->length;
                std::vector<int8_t> madeUp((size_t)(length >= 0 ? length : random.nextInt(60)));
                const int most = random.nextInt(2) == 0 ? 256 : 4;
                for (int8_t& byte : madeUp) byte = (int8_t)random.nextInt(most);
                if (opcode != 86) send(opcode, madeUp, "made up");
            }
            if (random.nextInt(3) == 0) {
                theClient().mouse.lastMouseX = theClient().interfaceInput.mouseX = theClient().mouse.clickX = random.nextInt(W);
                theClient().mouse.lastMouseY = theClient().interfaceInput.mouseY = theClient().mouse.clickY = random.nextInt(H);
                theClient().mouse.clickButton = random.nextInt(3);
            }
            if (random.nextInt(3) == 0) cycle();
            if (isPlaying() && random.nextInt(4) == 0) {
                guarded([&] { if (theClient().interfaces.topLevelInterface != -1) renderFrame(hd); });
                if (isPlaying() && theClient().miniMenu.size() > 1 && random.nextInt(2) == 0) {
                    const MiniMenu::Entry entry = theClient().miniMenu.entries[random.nextInt(theClient().miniMenu.size())];
                    guarded([&] { MenuActions::run(theClient(), entry); });
                }
            }
        }
        for (int i = 0; i < 5 && isPlaying(); i++) {
            cycle();
            if (isPlaying()) guarded([&] { if (theClient().interfaces.topLevelInterface != -1) renderFrame(hd); });
        }
        logouts += !isPlaying();
        std::printf("%s: %d packets, last %s\n", name.c_str(), received - before, at.c_str());
        std::fflush(stdout);
    }
    for (const auto& error : errors) std::printf("%5d %s\n", error.second, error.first.c_str());
    std::printf("%d sessions, %d packets, %d ended early, %d missed, %d web pages kept shut\n", sessions, received, logouts, failures, s_noNetwork.pages);
    return failures == 0 ? 0 : 1;
}

void runGame(const std::string& name, bool hd, const std::string& images, Array<int>& pixels) {
    rt4::seedRandomDouble(531LL);
    theClient().miniMapPicture.forget();
    bool minimap = theClient().miniMapPicture.update(theClient().user.plane);
    theClient().roofs.reset();
    check(std::string("minimap ") + (minimap ? "true" : "false") + " locs=" + std::to_string(theClient().miniMapPicture.icons.size()));
    theClient().camera.mode = Camera::FOLLOW;
    theClient().camera.followedX = theClient().players.self->xFine;
    theClient().camera.followedY = theClient().players.self->yFine;
    theClient().gameView.isLoading = false;
    setOverheads();
    theClient().chat.size = 0;
    for (const ChatLine& line : CHAT_LINES) theClient().chat.add(javaText(line.name), line.type, javaText(line.text));
    theClient().miniMenu.walkText = LocalizedText::of(Phrase::WALKHERE);  // client's login reset
    for (const PlayerOption& option : PLAYER_OPTIONS) {
        theClient().user.options[option.slot - 1] = javaText(option.text);
        theClient().user.cursors[option.slot - 1] = -1;
        theClient().user.secondaryOptions[option.slot - 1] = option.top == 0;
    }
    const int* const s = STYLED_MENU;
    theClient().miniMenu.style = {s[0], s[1], s[2], s[3], s[4], s[5], s[6], s[7], s[8], s[9], s[10]};
    // the outbound cipher as login keys it, with a fixed seed
    theClient().protocol.outboundBuffer.setKey(Array<int>{11, 22, 33, 44});
    theClient().protocol.outboundBuffer.offset = 0;
    theClient().interfaceInput.mouseX = -1;
    theClient().interfaceInput.mouseY = -1;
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
        } catch (const std::exception& t) {
            result = originalName(t);
        }
        uint64_t h = hashPixels(hd, pixels);
        check("game " + std::to_string(v) + " interface=" + std::to_string(view[0]) + " yaw=" + std::to_string(view[1])
              + " pitch=" + std::to_string(view[2]) + " " + result + " cam=" + std::to_string(theClient().camera.view.x) + ","
              + std::to_string(theClient().camera.view.y) + "," + std::to_string(theClient().camera.view.height) + " pixels=" + std::to_string((long long)h));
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
            theClient().miniMenu.isOpen = false;
            theClient().miniMenu.isStyled = probe[5] != 0;
            // GameLoop.draw
            theClient().interfaceInput.mouseX = probe[3];
            theClient().interfaceInput.mouseY = probe[4];
            theClient().miniMenu.clear();
            drawFrame(iface, probe[1], probe[2], hd);
            theClient().miniMenu.sort();
            theClient().interfaceDrawing.drawTooltip();
        } catch (const std::exception& t) {
            result = originalName(t);
        }
        uint64_t h = hashPixels(hd, pixels);
        check("menu " + std::to_string(p) + " interface=" + std::to_string(probe[0]) + " mouse=" + std::to_string(probe[3]) + ","
              + std::to_string(probe[4]) + " " + result + " picked=" + std::to_string(theClient().picks.keys.size()) + " size="
              + std::to_string(theClient().miniMenu.size()) + " pixels=" + std::to_string((long long)h));
        if (!images.empty()) writePpm(images + "/" + (hd ? "hd-" : "") + "menu-" + name + "-" + std::to_string(p) + ".ppm", pixels);
        for (int i = 0; i < theClient().miniMenu.size(); i++) {
            check("  " + std::to_string(i) + " " + jstr(theClient().miniMenu.entries[i].text()) + " action=" + std::to_string(theClient().miniMenu.entries[i].action)
                  + " cursor=" + std::to_string(theClient().miniMenu.entries[i].cursor) + " key=" + std::to_string((long long)theClient().miniMenu.entries[i].key) + " args="
                  + std::to_string(theClient().miniMenu.entries[i].a) + "," + std::to_string(theClient().miniMenu.entries[i].b));
        }
        result = "ok";
        try {
            // a click where the mouse is (ScriptRunner.layoutMiniMenu opens the menu)
            theClient().mouse.clickX = probe[3];
            theClient().mouse.clickY = probe[4];
            theClient().miniMenu.waiting = MiniMenu::NOTHING;
            theClient().miniMenu.open();
            // the mouse moved onto the top entry, which the menu highlights
            theClient().mouse.lastMouseX = theClient().miniMenu.x + 10;
            theClient().mouse.lastMouseY = theClient().miniMenu.y + 31;
            drawFrame(iface, probe[1], probe[2], hd);
            theClient().miniMenu.sort();
            if (theClient().miniMenu.isOpen) theClient().miniMenu.draw();
        } catch (const std::exception& t) {
            result = originalName(t);
        }
        h = hashPixels(hd, pixels);
        check("menu " + std::to_string(p) + " open=" + (theClient().miniMenu.isOpen ? "true" : "false") + " styled="
              + (theClient().miniMenu.isStyled ? "true" : "false") + " " + result + " at=" + std::to_string(theClient().miniMenu.x) + ","
              + std::to_string(theClient().miniMenu.y) + " " + std::to_string(theClient().miniMenu.width) + "x"
              + std::to_string(theClient().miniMenu.height) + " pixels=" + std::to_string((long long)h));
        if (!images.empty()) writePpm(images + "/" + (hd ? "hd-" : "") + "menu-" + name + "-" + std::to_string(p) + "-open.ppm", pixels);
        theClient().miniMenu.isOpen = false;
        theClient().miniMenu.isStyled = false;
        // every entry chosen in turn (MiniMenu.doAction), top first: the packets it sends
        for (int i = theClient().miniMenu.size() - 1; i >= 1; i--) {
            result = "ok";
            try {
                MenuActions::run(theClient(), theClient().miniMenu.entries[i]);
            } catch (const std::exception& t) {
                result = originalName(t);
            }
            std::string bytes;
            for (int b = 0; b < theClient().protocol.outboundBuffer.offset; b++) {
                char hex[3];
                std::snprintf(hex, sizeof hex, "%02x", theClient().protocol.outboundBuffer.data[b] & 0xFF);
                bytes += hex;
            }
            theClient().protocol.outboundBuffer.offset = 0;
            check("  do " + std::to_string(i) + " " + result + " sent=" + bytes + " cross=" + std::to_string(theClient().cross.type) + ","
                  + std::to_string(theClient().cross.x) + "," + std::to_string(theClient().cross.y) + " target=" + std::to_string(theClient().selection.kind == Selection::ITEM ? 1 : 0) + ","
                  + (theClient().selection.kind == Selection::COMPONENT ? "true" : "false"));
        }
        theClient().selection.clear();
        // a left click at the probe point (Protocol.processDefaultAction, menu closed): the top
        // entry through MiniMenu.processClick, or an inventory object picked up to drag
        result = "ok";
        try {
            theClient().mouse.clickButton = 1;
            theClient().mouse.clickX = probe[3];
            theClient().mouse.clickY = probe[4];
            theClient().miniMenu.handleClick();
        } catch (const std::exception& t) {
            result = originalName(t);
        }
        std::string bytes;
        for (int b = 0; b < theClient().protocol.outboundBuffer.offset; b++) {
            char hex[3];
            std::snprintf(hex, sizeof hex, "%02x", theClient().protocol.outboundBuffer.data[b] & 0xFF);
            bytes += hex;
        }
        theClient().protocol.outboundBuffer.offset = 0;
        check("  click " + result + " sent=" + bytes + " state=" + std::to_string((int)theClient().miniMenu.waiting) + " open="
              + sbool(theClient().miniMenu.isOpen) + " drag="
              + std::to_string(theClient().heldItem.inventory == nullptr ? -1 : theClient().heldItem.inventory->id) + ","
              + std::to_string(theClient().heldItem.slot) + " target=" + std::to_string(theClient().selection.kind == Selection::ITEM ? 1 : 0) + ","
              + sbool(theClient().selection.kind == Selection::COMPONENT));
        theClient().mouse.clickButton = 0;
        theClient().miniMenu.waiting = MiniMenu::NOTHING;
        theClient().miniMenu.isOpen = false;
        theClient().heldItem.inventory = nullptr;
        if (probe[6] == 0) {
            theClient().selection.clear();
        }
    }
    if (name == "lumbridge") {
        runProtocol(hd, images, pixels);
        runWorldMap(hd, images, pixels);
    }
}

// Not in the original, where these people vanish: animations of parts of a body that has no places for them.
void testPartAnimation() {
    theClient().config.keepsMistakes = false;
    int moved = 0;
    for (const auto& spec : PLAYERS) {
        const Ref<Player> player = theClient().players.players[spec[0]];
        if (spec[7] == -1 || player == nullptr || player->appearance == nullptr || player->getBasType(theClient())->placesParts()) continue;
        const Ref<Model> still = player->appearance->getBodyModel(theClient(), BodyPose());
        const std::vector<int> before(still->vertexY.begin(), still->vertexY.end());
        Animation parts[BodyPose::PARTS];
        BodyPose pose;
        pose.parts = parts;
        for (Animation& part : parts) part.start(spec[7], 0);
        for (int frame = 0; frame < seqFrames(spec[7]); frame++) {
            for (Animation& part : parts) part.frame = frame, part.nextFrame = -1, part.time = 1;
            const Ref<Model> model = player->appearance->getBodyModel(theClient(), pose);
            if (model != nullptr && !std::equal(before.begin(), before.end(), model->vertexY.begin())) moved++;
        }
    }
    if (moved == 0) failures++;
    std::printf("%s parts of a body are animated: %d frames\n", moved == 0 ? "FAIL" : "ok  ", moved);
}

// Not in the original: who is drawn when there is no room for everybody.
void testPlayerLimit() {
    Client& client = theClient();
    PlayerLimit& limit = client.playerLimit;
    int wrong = 0;
    const auto expect = [&wrong](bool isRight, const char* what) {
        if (!isRight) wrong++, std::printf("FAIL player limit: %s\n", what);
    };
    Player& self = *client.players.self;
    const int faced = self.faceEntity, cycle = client.cycle, size = client.players.size, selfId = client.players.selfId;
    std::vector<int> ids(client.players.ids.begin(), client.players.ids.begin() + size);
    const int FIRST = 1000, COUNT = 40;
    client.players.selfId = 7;
    client.players.size = COUNT;
    self.faceEntity = -1;
    for (int i = 0; i < COUNT; i++) {
        const Ref<Player> player = makeRef<Player>();
        player->appearance = makeOwned<PlayerAppearance>();
        player->xFine = self.xFine + (i + 1) * 128;
        player->yFine = self.yFine;
        client.players.players[FIRST + i] = player;
        client.players.ids[i] = FIRST + i;
    }
    const auto at = [&client](int i) -> Player& { return *client.players.players[1000 + i]; };
    const auto drawn = [&] {
        int count = 0;
        for (int i = 0; i < COUNT; i++) count += !at(i).isLeftOut && !at(i).isUnder;
        return count;
    };
    limit.choose(100);
    expect(drawn() == COUNT, "all with enough room");
    limit.choose(15);
    expect(drawn() == 15 && !at(14).isLeftOut && at(15).isLeftOut, "the nearest");
    at(15).xFine -= 192;  // a little nearer than the last one
    limit.choose(15);
    expect(at(15).isLeftOut && !at(14).isLeftOut, "stays the same for a small difference");
    self.faceEntity = 32768 + FIRST + 39;
    at(38).faceEntity = 32768 + 7;
    limit.choose(15);
    expect(!at(39).isLeftOut && !at(38).isLeftOut && drawn() == 15, "who has to do with the user");
    self.faceEntity = at(38).faceEntity = -1;
    client.cycle += 1000;
    limit.choose(15);
    expect(!at(39).isLeftOut, "for a while after");
    client.cycle += 1000;
    limit.choose(15);
    expect(at(39).isLeftOut && at(38).isLeftOut && drawn() == 15, "not for ever");
    for (int i = 0; i < 5; i++) at(i).xFine = self.xFine + 70;  // on their way, together
    limit.choose(100);
    expect(drawn() == COUNT - 4 && !at(0).isUnder && at(1).isUnder, "one of those at the same place");
    self.faceEntity = 32768 + FIRST + 3;
    limit.choose(100);
    expect(drawn() == COUNT - 4 && !at(3).isUnder && at(0).isUnder, "the one who has to do with the user");
    limit.choose(15);
    expect(drawn() == 15, "the others don't take a place");

    // Behind others
    PlayerSight::judge(at(20), 2, 24);
    PlayerSight::judge(at(20), 0, 24);
    expect(!at(20).isHidden, "not hidden at once");
    PlayerSight::judge(at(20), 2, 24);
    expect(at(20).isHidden, "hidden after three frames");
    limit.choose(100);
    expect(drawn() == COUNT - 4 && limit.drawn() == COUNT - 5, "who is hidden takes no place");
    PlayerSight::judge(at(20), 4, 24);
    expect(at(20).isHidden, "stays hidden for a small difference");
    PlayerSight::judge(at(20), 5, 24);
    expect(!at(20).isHidden, "comes out");
    for (int i = 0; i < 3; i++) PlayerSight::judge(at(20), 0, 5);
    expect(!at(20).isHidden, "too few points to tell");

    // How it follows the memory
    const int64_t mb = 1 << 20;
    limit.choose(30);
    limit.adjust(8 * mb, 0, mb / 16, 0);
    expect(limit.limit() == 30 + 64, "grows into half of what is free");
    expect(limit.adjust(-mb / 4, 0, mb / 16, 1000) && limit.limit() == 94, "tidies up first");
    limit.adjust(-mb / 4, 0, mb / 16, 1250);
    expect(limit.limit() == 26, "then draws fewer");
    limit.choose(limit.limit());
    limit.adjust(8 * mb, 0, mb / 16, 2000);
    expect(limit.limit() == 26, "doesn't grow again at once");
    limit.adjust(8 * mb, 0, mb / 16, 12000);
    expect(limit.limit() == 26 + 64, "but later");
    limit.adjust(2 * mb, 30, mb / 16, 12250);
    expect(limit.limit() == 26, "keeps room for those out of view");
    for (int i = 0; i < 20; i++) limit.adjust(-9 * mb, 0, mb / 16, 13000);
    expect(limit.limit() == PlayerLimit::LEAST, "always draws some");

    for (int i = 0; i < COUNT; i++) client.players.players[FIRST + i] = nullptr;
    std::copy(ids.begin(), ids.end(), client.players.ids.begin());
    client.players.size = size;
    client.players.selfId = selfId;
    client.cycle = cycle;
    self.faceEntity = faced;
    failures += wrong;
    if (wrong == 0) std::printf("ok   player limit\n");
}

// Not in the original: with depths the nearest is seen in whatever order they come, unless it is the ground.
void testChipDepths() {
    typedef TriangleList::Triangle Triangle;
    const std::vector<int> palette(65536, 0);
    const auto triangle = [](int rgb, int depth, int alpha, bool isGround) {
        return Triangle{TriangleList::FLAT, alpha, {{0, 0, 0, depth * 16}, {40, 0, 0, depth * 16}, {0, 40, 0, depth * 16}}, rgb, 0, {}, {}, {}, isGround, 0};
    };
    const auto draw = [&](const std::vector<Triangle>& all) {
        std::vector<int> pixels(32 * 32, 0);
        ChipFiller chip;
        chip.usesDepth = true;
        chip.clearDepths(32 * 32);
        for (const Triangle& one : all) chip.fill({pixels.data(), 32, 32, 32, 16, 16}, one, ChipFiller::Texture(), ArrayView<const int>(palette.data(), 65536));
        return pixels[5 * 32 + 5];
    };
    const Triangle front = triangle(0xFF, 500, 0, false), back = triangle(0xFF00, 501, 0, false), ground = triangle(0xFF0000, 400, 0, true), glass = triangle(0xFFFFFF, 450, 128, false);
    int wrong = 0;
    wrong += draw({front, back}) != 0xFF || draw({back, front}) != 0xFF;
    wrong += draw({back, ground}) != 0xFF0000 || draw({ground, back}) != 0xFF00;  // hides what was behind it, but nothing that comes later
    wrong += draw({glass, back}) != 0xFF00;  // leaves no depth, so it has to come last
    wrong += draw({back, glass}) == 0xFF00 || draw({back, glass}) == 0xFFFFFF;
    failures += wrong;
    if (wrong == 0) std::printf("ok   depths of the chip\n");
    else std::printf("FAIL depths of the chip: %d\n", wrong);
}

// Not in the original: what is see-through waits for what else is there, but not for the ground, which has to hide it.
void testGroundBeforeSeeThrough() {
    Client& client = theClient();
    Rasteriser& rasteriser = client.rasteriser;
    FrameBuffer picture(client, Array<int>(64 * 64), 64, 64);
    picture.makeTarget();
    rasteriser.prepare();
    rasteriser.resetCenter();
    const bool usedList = rasteriser.usesList, filledAsChip = rasteriser.fillsAsChip, usedDepth = rasteriser.usesDepth;
    rasteriser.usesList = rasteriser.fillsAsChip = rasteriser.usesDepth = true;
    const auto add = [&](int rgb, int depth, int alpha, bool isGround) {
        rasteriser.alpha = alpha;
        rasteriser.isGround = isGround;
        rasteriser.fillTriangle({0, 0, 0, depth * 16}, {60, 0, 0, depth * 16}, {0, 60, 0, depth * 16}, rgb);
        rasteriser.alpha = 0;
        rasteriser.isGround = false;
    };
    const auto seen = [&] { return picture.pixels[10 * 64 + 10] & 0xFFFFFF; };
    int wrong = 0;
    {
        const Rasteriser::Listing listing(rasteriser);
        add(0x0000FF, 900, 0, true);
        add(0xFFFFFF, 890, 128, false);  // ripples on a pond
        add(0x00FF00, 400, 0, true);     // and a hill before them
    }
    wrong += seen() != 0x00FF00;
    {
        const Rasteriser::Listing listing(rasteriser);
        add(0x0000FF, 900, 0, true);
        add(0xFFFFFF, 500, 128, false);  // glass
        add(0xFF0000, 600, 0, false);    // and what stands behind it, though it comes later
    }
    wrong += (seen() & 0xFF0000) != 0xFF0000 || (seen() & 0xFF) < 64;
    rasteriser.usesList = usedList;
    rasteriser.fillsAsChip = filledAsChip;
    rasteriser.usesDepth = usedDepth;
    client.raster.frameBuffer->makeTarget();
    rasteriser.prepare();
    rasteriser.resetCenter();
    failures += wrong;
    if (wrong == 0) std::printf("ok   ground before what is see-through\n");
    else std::printf("FAIL ground before what is see-through: %d\n", wrong);
}

// Not in the original: a PlayStation 2's vector unit gets a matrix instead of the steps that the client takes.
void testViewMatrix() {
    int wrong = 0;
    const ModelView views[] = {
        {false, 0, 65536, 20000, 62409, -30000, 58267, 100, -300, 900, 0, 0, 0, 256, 256},
        {true, 46341, -46341, 0, 65536, 65536, 0, -1200, 40, 2500, 0, 0, 0, 256, 256},
        {true, -65536, 0, 60000, 26364, 12345, -64363, 5, 6, 7, 0, 0, 0, 383, 200},
    };
    for (const ModelView& view : views) {
        float matrix[3][4];
        view.toMatrix(matrix);
        const int places[][3] = {{0, 0, 0}, {128, 0, 0}, {0, -500, 0}, {0, 0, 77}, {-900, 333, 1200}};
        for (const auto& place : places) {
            int seen[] = {place[0], place[1], place[2]};
            view.apply(seen[0], seen[1], seen[2]);
            for (int i = 0; i < 3; i++) {
                const float exact = matrix[i][0] * (float)place[0] + matrix[i][1] * (float)place[1] + matrix[i][2] * (float)place[2] + matrix[i][3];
                wrong += exact < (float)seen[i] - 4 || exact > (float)seen[i] + 4;  // each step rounds
            }
        }
    }
    failures += wrong;
    if (wrong == 0) std::printf("ok   the view as a matrix\n");
    else std::printf("FAIL the view as a matrix: %d\n", wrong);
}

// Not in the original: what goes into a list comes out of it.
void testTriangleList() {
    typedef TriangleList::Triangle Triangle;
    TriangleList list;
    int wrong = 0;
    const int away = 1 << 20, most = std::numeric_limits<int>::max(), least = std::numeric_limits<int>::min();
    const std::vector<Triangle> all = {
        {TriangleList::FLAT, 0, {{1, 2, 0}, {-3, 4, 0}, {32767, -32768, 0}}, 0xFEDCBA, 0, {}, {}, {}, false, 0},
        {TriangleList::FLAT, 254, {{1, 2, 0}, {-3, away, 0}, {5, 6, 0}}, 1, 0, {}, {}, {}, false, 0},
        {TriangleList::SHADED, 255, {{1, 2, 0}, {3, 4, 65535}, {5, 6, 127}}, 0, 0, {}, {}, {}, false, 0},
        {TriangleList::SHADED, 1, {{-away, 2, 3}, {3, 4, colors::NO_COLOR}, {5, 6, -1}}, 0, 0, {}, {}, {}, false, 0},
        {TriangleList::GROUND_TEXTURE, 0, {{1, 2, 3}, {4, 5, 6}, {7, 8, 9}}, 0, 0, {most, least, 0}, {-1, 1, away}, {70000, -70000, 5}, false, 0},
        {TriangleList::MODEL_TEXTURE, 10, {{-1, -2, 126}, {4, 5, 2}, {7, 8, 64}}, 0, 0, {1, 2, 3}, {4, 5, 6}, {7, 8, 9}, false, 0},
        {TriangleList::MARK, 0, {{764, 502, 0}, {}, {}}, 0, 0, {}, {}, {}, false, 0},
    };
    const auto same = [](const Triangle& a, const Triangle& b) {
        const auto place = [](const Rasteriser::Place& one, const Rasteriser::Place& other) { return one.x == other.x && one.y == other.y && one.z == other.z; };
        bool is = a.kind == b.kind && a.alpha == b.alpha && a.rgb == b.rgb && place(a.p, b.p) && place(a.m, b.m) && place(a.n, b.n);
        for (int i = 0; i < 3; i++) is = is && a.corners[i].x == b.corners[i].x && a.corners[i].y == b.corners[i].y && a.corners[i].color == b.corners[i].color;
        return is;
    };
    const Array<int> pixels(1), others(1);
    const auto add = [&](const Triangle& one) {
        const bool textured = one.kind == TriangleList::GROUND_TEXTURE || one.kind == TriangleList::MODEL_TEXTURE;
        return textured ? list.addTextured(one, 5, one.kind == TriangleList::MODEL_TEXTURE ? others : pixels) : list.add(one);
    };
    for (int round = 0; round < 2; round++) {  // the second time after it has been cleared
        size_t added = 0, read = 0;
        while (add(all[added % all.size()])) added++;
        wrong += added < 1000 || list.bytes() > TriangleList::BYTES || list.textures().size() != 2;
        list.forEach([&](const Triangle& one) {
            wrong += !same(one, all[read % all.size()]);
            if (one.kind == TriangleList::MODEL_TEXTURE) wrong += list.textures()[one.texture].pixels.colors != others;
            read++;
        });
        wrong += read != added;
        list.clear();
        wrong += !list.empty() || !list.textures().empty();
    }
    for (int i = 0; i <= TriangleList::MOST_TEXTURES; i++) wrong += list.addTextured(all[4], i, pixels) != (i < TriangleList::MOST_TEXTURES);
    failures += wrong;
    std::printf("%s triangle list\n", wrong == 0 ? "ok  " : "FAIL");
}

// Not in the original: kinds of NPCs that take turns. Every kind here has two NPCs, a tile farther than the last kind.
void testNpcLimit() {
    Client& client = theClient();
    NpcLimit& limit = client.npcLimit;
    int wrong = 0;
    const auto expect = [&wrong](bool isRight, const char* what) {
        if (!isRight) wrong++, std::printf("FAIL npc limit: %s\n", what);
    };
    Player& self = *client.players.self;
    const int faced = self.faceEntity, cycle = client.cycle, size = client.npcs.size, selfId = client.players.selfId;
    std::vector<int> ids;
    for (int i = 0; i < std::max(size, 24); i++) ids.push_back(client.npcs.ids[i]);
    const int FIRST = 5000, KINDS = 12;
    self.faceEntity = -1;
    client.players.selfId = 7;
    client.npcs.size = 2 * KINDS;
    for (int i = 0; i < 2 * KINDS; i++) {
        const Ref<Npc> npc = makeRef<Npc>();
        const Ref<NpcType> type = makeRef<NpcType>();
        type->id = 20000 + i % KINDS;
        npc->setType(type);
        npc->faceEntity = -1;
        npc->xFine = self.xFine + (i % KINDS + 1) * 128;
        npc->yFine = self.yFine;
        client.npcs.npcs[FIRST + i] = npc;
        client.npcs.ids[i] = FIRST + i;
    }
    const auto isDrawn = [&](int kind) {
        const bool first = !client.npcs.npcs[FIRST + kind]->isLeftOut, second = !client.npcs.npcs[FIRST + KINDS + kind]->isLeftOut;
        expect(first == second, "a kind stays together");
        return first;
    };
    const auto shown = [&] {
        std::vector<int> all;
        for (int i = 0; i < KINDS; i++) if (isDrawn(i)) all.push_back(i);
        return all;
    };
    limit.choose(KINDS, 1000);
    expect((int)shown().size() == KINDS && limit.waiting() == 0, "all with enough room");
    limit.choose(6, 10000);
    const std::vector<int> before = shown();
    expect(before.size() == 6 && limit.drawn() == 6 && limit.waiting() == 6 && isDrawn(0) && isDrawn(1) && isDrawn(2), "the nearest");
    limit.choose(6, 10000 + NpcLimit::TURN - 1);
    expect(shown() == before, "a turn lasts");
    std::vector<int> times(KINDS);
    for (int turn = 1; turn <= 3; turn++) {
        limit.choose(6, 10000 + turn * NpcLimit::TURN);
        expect(shown().size() == 6, "never more than there is room for");
        for (int one : shown()) times[one]++;
    }
    expect(std::all_of(times.begin(), times.end(), [](int count) { return count >= 1; }) && times[0] == 3, "all get a turn");
    self.faceEntity = FIRST + 11;
    client.npcs.npcs[FIRST + KINDS + 10]->faceEntity = 32768 + 7;
    for (int turn = 4; turn < 8; turn++) {
        limit.choose(6, 10000 + turn * NpcLimit::TURN);
        expect(isDrawn(11) && isDrawn(10) && shown().size() == 6, "who has to do with the user");
        expect(client.npcs.npcs[FIRST + 11]->isKnown && !client.npcs.npcs[FIRST + KINDS + 11]->isKnown, "only that one, not all of its kind");
    }

    // How it follows the memory
    const int64_t mb = 1 << 20;
    limit.choose(KINDS, 100000);
    expect(!limit.adjust(mb, mb / 8, 100000) && limit.limit() == NpcLimit::NO_LIMIT, "no limit while there is room");
    expect(limit.adjust(-mb / 4, mb / 8, 100000) && limit.limit() == 10, "as many fewer as needed");
    limit.adjust(-mb / 4, mb / 8, 100250);
    expect(limit.limit() == 10, "waits for what that gave");
    limit.adjust(-10 * mb, mb / 8, 102000);
    expect(limit.limit() == NpcLimit::LEAST, "never fewer than a few");
    limit.choose(limit.limit(), 102000);
    limit.adjust(mb, mb / 8, 103000);
    expect(limit.limit() == NpcLimit::LEAST, "not more at once");
    limit.adjust(mb, mb / 8, 111000);
    expect(limit.limit() == NpcLimit::LEAST + 1, "one more at a time");
    limit.choose(KINDS, 112000);
    limit.adjust(mb, mb / 8, 113000);
    expect(limit.limit() == NpcLimit::NO_LIMIT, "no limit when none wait");

    for (int i = 0; i < 2 * KINDS; i++) client.npcs.npcs[FIRST + i] = nullptr;
    for (size_t i = 0; i < ids.size(); i++) client.npcs.ids[(int)i] = ids[i];
    client.npcs.size = size;
    client.players.selfId = selfId;
    client.cycle = cycle;
    self.faceEntity = faced;
    failures += wrong;
    if (wrong == 0) std::printf("ok   npc limit\n");
}

// Not in the original: the minimap in 16-bit colours, against the whole one. Changes the picture that is being drawn on.
// The order of the components in each layer of all interfaces, against looking through all of them
void testLayerParts() {
    InterfaceList& interfaces = theClient().interfaces;
    int layers = 0, wrong = 0, refused = 0;
    for (int id = 0; id < interfaces.components.length(); id++) {
        if (interfaces.interfaceProvider->getGroupCapacity(id) <= 0) continue;
        bool isThere = false;
        try {
            for (int i = 0; i < 100 && !isThere; i++) isThere = interfaces.load(id);
        } catch (const Error&) {
            refused++;  // with layers in each other
        }
        if (!isThere) continue;
        const Array<Ref<Component>> all = interfaces.components.at(id);
        const auto compare = [&](int layer) {
            const LayerParts parts(all, layer);
            int at = parts.first();
            for (int i = 0; i < all.length(); i++) {
                if (all[i] == nullptr || all[i]->layer != layer) continue;
                if (at != i) { wrong++; return; }
                at = parts.after(i);
            }
            if (at != -1) wrong++;
            layers++;
        };
        for (int round = 0; round < 2; round++) {
            compare(-1);
            for (int i = 0; i < all.length(); i++) if (all[i] != nullptr) compare(all[i]->id);
            for (int i = 0; i < all.length(); i += 7) all[i] = nullptr;  // as when some of them have gone
        }
        interfaces.unload(id);
    }
    const bool isRight = layers > 1000 && wrong == 0;
    if (!isRight) failures++;
    std::printf("%s layers of interfaces: %d, %d wrong; %d interfaces refused\n", isRight ? "ok  " : "FAIL", layers, wrong, refused);
}

// Not in the original: NPCs with fewer triangles (SimpleModel) beside the whole ones, each kind whole, for near and for far away, still and walking, near and far
void testSimpleNpcs(const std::string& images) {
    Client& client = theClient();
    const int kinds[] = {1, 9, 49, 73, 81, 82, 83, 84, 90, 100, 111, 112, 117, 178, 708, 941};
    const int COLUMN = 90, ROW = 400, COLUMNS = 18;
    SoftwareSprite sheet(COLUMN * COLUMNS, ROW * 3);
    sheet.makeTarget(client);
    std::fill(sheet.pixels.begin(), sheet.pixels.end(), 0x606858);
    int wrong = 0, sum[3] = {0, 0, 0};  // whole, simple for near and for far away
    for (int i = 0; i < 48; i++) {
        const Ref<NpcType> type = client.npcTypes.get(kinds[i / 3]);
        client.simpleModels.isOn = i % 3 > 0;
        client.npcTypes.models.clear();
        const int step = type->bastypeid == -1 ? -1 : client.basTypes.get(type->bastypeid)->walk.ahead;
        const Ref<SeqType> walk = step == -1 ? Ref<SeqType>() : client.seqTypes.get(step);
        BodyPose pose;
        pose.isFar = i % 3 == 2;
        int triangles = 0;
        for (int row = 0; row < 3; row++) {
            if (row == 1 && walk != nullptr) { pose.movement.seq = walk.get(); pose.movement.frame = 2; pose.movement.nextFrame = -1; }
            Ref<Model> body;
            for (int j = 0; j < 100 && body == nullptr; j++) body = type->getBodyModel(client, pose);
            if (body == nullptr) { wrong++; break; }
            triangles = body->triangleCount;
            const int left = i % COLUMNS * COLUMN, top = i / COLUMNS * ROW + row * 160;
            client.raster.setClip(left, top, left + COLUMN, top + (row < 2 ? 160 : 80));
            client.rasteriser.prepare();
            client.rasteriser.resetCenter();
            const int distance = (row < 2 ? 750 : 1700) * type->size;
            body->draw(client, 1800, 0, 128, 0, 100 * type->size + (MathUtils::sin.at(128) * distance >> 16), MathUtils::cos.at(128) * distance >> 16, -1);
        }
        sum[i % 3] += triangles;
        std::printf("%s%s: %d%s", i % 3 == 0 ? "     " : ", ", i % 3 == 0 ? type->name.toUtf8().c_str() : i % 3 == 1 ? "near" : "far", triangles, i % 3 == 2 ? "\n" : "");
    }
    client.simpleModels.isOn = false;
    client.npcTypes.models.clear();
    if (!images.empty()) {
        std::FILE* const f = std::fopen((images + "/npcs.ppm").c_str(), "wb");
        std::fprintf(f, "P6\n%d %d\n255\n", sheet.width, sheet.height);
        for (int pixel : sheet.pixels) for (int shift : {16, 8, 0}) std::fputc(pixel >> shift & 0xFF, f);
        std::fclose(f);
    }
    client.raster.frameBuffer->makeTarget();
    client.rasteriser.prepare();
    client.rasteriser.resetCenter();
    const bool isRight = wrong == 0 && sum[2] < sum[1] && sum[1] < sum[0] && sum[2] * 100 < sum[0] * 60;
    if (!isRight) failures++;
    std::printf("%s simple NPCs: %d near and %d far for %d, %d wrong\n", isRight ? "ok  " : "FAIL", sum[1], sum[2], sum[0], wrong);
}

// Not in the original: a console keeps only the frames that were asked for. An NPC moves the same when another animation has
// asked for the first of its two frames already, and not for the second. Then it is moved by its parts (PartPoser), which only
// rounds in another way.
void testSharedFrames() {
    Client& client = theClient();
    const bool wasOn = ConsoleProfile::isOn(), wasSd = ConsoleProfile::isSd();
    const int tweening = client.seqTypes.tweening();
    client.seqTypes.setTweening(SeqType::ALL);
    int wrong = 0, poses = 0, most = 0;
    for (const int kind : {1, 9, 49, 73, 81, 82, 90, 100, 111, 112, 117, 178}) {
        const Ref<NpcType> type = client.npcTypes.get(kind);
        const int step = type->bastypeid == -1 ? -1 : client.basTypes.get(type->bastypeid)->walk.ahead;
        if (step == -1) continue;
        std::vector<int> places[3];
        for (int way = 0; way < 3; way++) {
            const bool isShared = way > 0;
            client.partPoser.isAllowed = way == 2;
            ConsoleProfile::turn(isShared, isShared);
            client.seqTypes.clear();
            const Ref<SeqType> walk = client.seqTypes.get(step);
            if (walk->frames.length() < 2 || walk->frames[0] == walk->frames[1] || (walk->frames[0] ^ walk->frames[1]) >> 16 != 0) break;
            if (isShared) {
                SeqType other;
                other.frames = UniqueArray<int>(1);
                other.frames[0] = walk->frames[0];
                const Ref<AnimFrameset> set = client.seqTypes.getAnimFrameset(other.frames[0], other);
                if (set == nullptr || set->has(walk->frames[1] & 0xFFFF)) { wrong++; break; }
            }
            BodyPose pose;
            pose.movement = AnimationFrame(walk, 0, 1, 1 + walk->frameDelay[0] / 2);
            const Ref<Model> body = type->getBodyModel(client, pose);
            if (body == nullptr) { wrong++; break; }
            for (const Array<int>& axis : {body->vertexX, body->vertexY, body->vertexZ}) places[way].insert(places[way].end(), axis.begin(), axis.begin() + body->vertexCount);
        }
        if (places[0].empty()) continue;
        poses++;
        if (places[0] != places[1] || places[2].size() != places[0].size()) { wrong++; continue; }
        for (size_t i = 0; i < places[0].size(); i++) most = std::max(most, std::abs(places[2][i] - places[0][i]));
    }
    client.partPoser.isAllowed = true;
    ConsoleProfile::turn(wasOn, wasSd);
    client.seqTypes.setTweening(tweening);
    client.seqTypes.clear();
    const bool isRight = wrong == 0 && poses >= 5 && most >= 1 && most <= 4;
    if (!isRight) failures++;
    std::printf("%s frames that animations share: %d poses, %d wrong; by parts off by %d at most\n", isRight ? "ok  " : "FAIL", poses, wrong, most);
}

template <typename T>
bool same(const Array<T>& x, const Array<T>& y) { return (bool)x == (bool)y && (!x || (x.length() == y.length() && std::equal(x.begin(), x.end(), y.begin()))); }

bool isSame(const RawModel& a, const RawModel& b) {
    return a.vertexCount == b.vertexCount && a.triangleCount == b.triangleCount && a.priority == b.priority && same(a.vertexX, b.vertexX) && same(a.vertexY, b.vertexY) && same(a.vertexZ, b.vertexZ) &&
           same(a.vertexBones, b.vertexBones) && same(a.triangleA, b.triangleA) && same(a.triangleB, b.triangleB) && same(a.triangleC, b.triangleC) && same(a.triangleColors, b.triangleColors) &&
           same(a.triangleTypes, b.triangleTypes) && same(a.trianglePriorities, b.trianglePriorities) && same(a.triangleAlpha, b.triangleAlpha) && same(a.triangleTextures, b.triangleTextures) &&
           same(a.triangleMappings, b.triangleMappings) && same(a.triangleBones, b.triangleBones) && (a.mappings ? a.mappings.length() : 0) == (b.mappings ? b.mappings.length() : 0);
}

// Not in the original: the simple models on the hard drive come back as they were made, and what is missing or damaged is made
// while the game goes on
void testKeptModels() {
    Js5& archive = *theClient().interfaces.modelProvider;
    const std::string folder = theClient().rasteriser.usesList ? "test_list_" : "test_";  // two of these run at the same time
    const auto open = [&](const char* name, int64_t most) { return makeOwned<FileOnDisk>(folder + name, FileOnDisk::READ_WRITE, most); };
    const auto removeAll = [&] { for (const char* const name : {MediaFiles::DATA, MediaFiles::INDEX}) std::remove((folder + name).c_str()); };
    int wrong = 0, kept = 0, steps = 0;
    std::vector<int> ids;
    for (int id = 0; id < archive.capacity(); id += 151) {
        const Ref<RawModel> whole = RawModel::create(archive, id);
        if (whole != nullptr && whole->triangleCount > 0) ids.push_back(id);
    }
    for (int round = 0; round < 3; round++) {  // made by the game, as they were kept, and after damage
        if (round == 0) removeAll();
        if (round == 2) {
            FileOnDisk file(folder + MediaFiles::DATA, FileOnDisk::READ_WRITE);
            const int8_t damage = 77;
            for (int64_t at = 600; at < file.length(); at += 5000) file.write(at, &damage, 1);
            file.close();
        }
        MediaFiles media;
        media.open(open);
        archive.useMedia(media, 7, MediaFiles::MODEL);
        SimpleModels models;
        for (const int id : ids) for (const bool isFar : {false, true}) if (models.get(archive, id, isFar) == nullptr) wrong++;
        const int all = 2 * (int)ids.size();
        if (round == 0 && models.waiting() != all) wrong++;
        if (round == 1 && models.waiting() != 0) wrong++;
        if (round == 2 && (models.waiting() == 0 || models.waiting() == all)) wrong++;
        for (; models.waiting() > 0; steps++) models.work();
        for (int i = 0; i < all; i++) {
            const int id = ids[i / 2];
            const SimpleModel::Detail detail = i % 2 == 0 ? SimpleModel::CLOSE_BY : SimpleModel::FAR_AWAY;
            const Ref<RawModel> whole = RawModel::create(archive, id), simple = SimpleModel::make(*whole, detail), found = models.get(archive, id, i % 2 == 1);
            const bool isWhole = simple->triangleCount * 10 >= whole->triangleCount * 9;
            if (!models.has(archive, id, detail) || !isSame(*found, isWhole ? *whole : *simple)) wrong++;
            if (!isWhole) kept++;
        }
        media.close();
    }
    archive.stopMedia();
    removeAll();
    const bool isRight = wrong == 0 && kept > 100;
    if (!isRight) failures++;
    std::printf("%s kept models: %d of %d, %d wrong, %d steps\n", isRight ? "ok  " : "FAIL", kept / 3, 2 * (int)ids.size(), wrong, steps);
}

// The same for things that stand by themselves, whole and simple
void testSimpleScenery(const std::string& images) {
    Client& client = theClient();
    const int kinds[] = {24266, 24265, 1278, 34384, 1171, 34383, 1276, 23987, 1393, 1309, 23983, 36068, 1392, 1281, 1299, 884, 34588, 36231, 1189, 1017, 36230, 348, 1018, 11743};
    const int SIZE = 200, COLUMNS = 8;
    SoftwareSprite sheet(SIZE * COLUMNS, SIZE * 6);
    sheet.makeTarget(client);
    std::fill(sheet.pixels.begin(), sheet.pixels.end(), 0x606858);
    int wrong = 0, whole = 0, simple = 0;
    for (int i = 0; i < 48; i++) {
        const Ref<LocType> type = client.locTypes.get(kinds[i / 2]);
        client.simpleModels.isOn = i % 2 == 1;
        client.locModels.clear();
        LocSite site(client, *type, 0, 52, 52, 0);
        const Ref<Entity> entity = client.locModels.getStill(*type, LocType::CENTREPIECE_STRAIGHT, 0, site, nullptr, false, false, nullptr).entity;
        if (entity == nullptr) { wrong++; continue; }
        SoftwareModel& model = *castRef<SoftwareModel>(entity);
        (i % 2 == 1 ? simple : whole) += model.triangleCount;
        const int left = i % COLUMNS * SIZE, top = i / COLUMNS * SIZE;
        client.raster.setClip(left, top, left + SIZE, top + SIZE);
        client.rasteriser.prepare();
        client.rasteriser.resetCenter();
        const Bounds& bounds = model.bounds();
        const int distance = std::max(300, std::max((int)bounds.radius * 2, -bounds.minY) * 3);
        model.draw(client, 200, 0, 200, 0, -bounds.minY / 2 + (MathUtils::sin.at(200) * distance >> 16), MathUtils::cos.at(200) * distance >> 16, -1);
        std::printf("%s%d%s", i % 2 == 0 ? ("     " + type->name.toUtf8() + ": ").c_str() : " to ", model.triangleCount, i % 2 == 1 ? "\n" : "");
    }
    client.simpleModels.isOn = false;
    if (!images.empty()) {
        std::FILE* const f = std::fopen((images + "/scenery.ppm").c_str(), "wb");
        std::fprintf(f, "P6\n%d %d\n255\n", sheet.width, sheet.height);
        for (int pixel : sheet.pixels) for (int shift : {16, 8, 0}) std::fputc(pixel >> shift & 0xFF, f);
        std::fclose(f);
    }
    client.raster.frameBuffer->makeTarget();
    client.rasteriser.prepare();
    client.rasteriser.resetCenter();
    const bool isRight = wrong == 0 && simple < whole;
    if (!isRight) failures++;
    std::printf("%s simple scenery: %d triangles for %d, %d wrong\n", isRight ? "ok  " : "FAIL", simple, whole, wrong);
}

// Models that are the same become one, others stay, and what nobody has any more goes.
void testModelPool() {
    Client& client = theClient();
    Js5& archive = *client.interfaces.modelProvider;
    ModelPool pool;
    int wrong = 0;
    const auto make = [&](int id, int ambient) {
        const Ref<RawModel> raw = RawModel::create(archive, id);
        raw->removeBones();
        const Ref<SoftwareModel> model = makeRef<SoftwareModel>(client, *raw, ambient, 768, -50, -10, -50);
        SoftwareModel::Packing packing;
        model->pack(packing);
        return model;
    };
    {
        std::vector<Ref<SoftwareModel>> kept;
        for (int id = 1200; id < 1400; id++) {
            const Ref<SoftwareModel> first = make(id, 64), bright = make(id, 90);
            if (!first->isPacked()) continue;
            const Ref<SoftwareModel> a = pool.share(first), again = pool.share(make(id, 64)), b = pool.share(bright);
            if (a != first || again != first || b == a) wrong++;
            for (int i = 0; i < a->triangleCount; i++) {
                SoftwareModel::ShownTriangle shown, expected;
                const Ref<SoftwareModel> other = i == 0 ? make(id, 90) : Ref<SoftwareModel>();
                if (other != nullptr && (b->getShown(i, shown) != other->getShown(i, expected) || shown.colors[0] != expected.colors[0] || shown.corners[2] != expected.corners[2])) wrong++;
            }
            if (id % 2 == 0) kept.push_back(a);
        }
        pool.forgetUnused();
        if (pool.models() == 0 || pool.models() > (int)kept.size()) wrong++;
        for (const Ref<SoftwareModel>& one : kept) if (pool.share(one) != one) wrong++;
    }
    pool.forgetUnused();
    const bool isRight = wrong == 0 && pool.models() == 0;
    if (!isRight) failures++;
    std::printf("%s pool of models: %d wrong, %d left\n", isRight ? "ok  " : "FAIL", wrong, pool.models());
}

// What decorates the ground: whole, light and leaning. On an even slope it leans as the original's, whose vertices follow the ground.
void testDecorations(const std::string& images) {
    Client& client = theClient();
    const int kinds[] = {4735, 4736, 4737, 4738, 4740, 5534, 33907, 1247, 33906, 33908, 1246, 1257};
    const int SIZE = 150, KINDS = 12;
    SoftwareSprite sheet(SIZE * KINDS, SIZE * 4);
    sheet.makeTarget(client);
    std::fill(sheet.pixels.begin(), sheet.pixels.end(), 0x506030);
    int wrong = 0, whole = 0, light = 0;
    Js5& archive = *client.interfaces.modelProvider;
    HeightMap heights(4, 4);
    for (int x = 0; x < 4; x++) for (int y = 0; y < 4; y++) heights.at(x, y) = -400 + x * 40 - y * 24;
    for (int i = 0; i < KINDS; i++) {
        const Ref<LocType> type = client.locTypes.get(kinds[i]);
        if (!type->isDecoration(LocType::GROUNDDECOR) || type->models.length() == 0) { wrong++; continue; }
        const Ref<RawModel> raw = RawModel::create(archive, type->models[0] & 0xFFFF);
        if (raw == nullptr) { wrong++; continue; }
        const Ref<RawModel> simple = SimpleModel::make(*raw, SimpleModel::DECORATION);
        whole += raw->triangleCount;
        light += simple->triangleCount;
        const Ref<SoftwareModel> models[] = {makeRef<SoftwareModel>(client, *raw, 64, 768, -50, -10, -50), makeRef<SoftwareModel>(client, *simple, 64, 768, -50, -10, -50)};
        std::printf("     %d: %d to %d\n", kinds[i], raw->triangleCount, simple->triangleCount);

        const int middle = (heights.at(1, 1) + heights.at(2, 1) + heights.at(1, 2) + heights.at(2, 2)) >> 2;
        const Ref<SoftwareModel> follows = models[0]->onTerrain(hillskew::FOLLOW, 0, heights, nullptr, 192, middle, 192, false);
        ModelView view = {};
        view.yawCos = view.pitchCos = view.cameraYawCos = 65536;
        view.zoom = view.zoomAcross = 256;
        view.leanX = 40 * 512;
        view.leanZ = -24 * 512;
        float matrix[3][4];
        view.toMatrix(matrix);
        for (int v = 0; v < raw->vertexCount; v++) {
            int at[3], expected[3];
            models[0]->getVertex(v, at);
            follows->getVertex(v, expected);
            const float exact = matrix[1][0] * at[0] + matrix[1][1] * at[1] + matrix[1][2] * at[2] + matrix[1][3];
            view.apply(at[0], at[1], at[2]);
            if (at[0] != expected[0] || std::abs(at[1] - expected[1]) > 2 || at[2] != expected[2] || std::abs(exact - (float)expected[1]) > 3) wrong++;
        }
        for (int row = 0; row < 4; row++) {
            client.raster.setClip(i * SIZE, row * SIZE, (i + 1) * SIZE, (row + 1) * SIZE);
            client.rasteriser.prepare();
            client.rasteriser.resetCenter();
            const int distance = row < 2 ? 400 : 1100;
            models[row % 2]->draw(client, 200, 0, 200, 0, 20 + (MathUtils::sin.at(200) * distance >> 16), MathUtils::cos.at(200) * distance >> 16, -1);
        }
    }
    if (!images.empty()) {
        std::FILE* const f = std::fopen((images + "/decorations.ppm").c_str(), "wb");
        std::fprintf(f, "P6\n%d %d\n255\n", sheet.width, sheet.height);
        for (int pixel : sheet.pixels) for (int shift : {16, 8, 0}) std::fputc(pixel >> shift & 0xFF, f);
        std::fclose(f);
    }
    client.raster.frameBuffer->makeTarget();
    client.rasteriser.prepare();
    client.rasteriser.resetCenter();
    const bool isRight = wrong == 0 && light * 2 < whole;
    if (!isRight) failures++;
    std::printf("%s decorations: %d triangles for %d, %d wrong\n", isRight ? "ok  " : "FAIL", light, whole, wrong);
}

// The same for players
void testSimpleModels(const std::string& images) {
    Client& client = theClient();
    const int OBJ = PlayerAppearance::OBJ;
    struct Outfit { bool female; std::vector<std::pair<int, int>> worn; };  // part, item
    const Outfit outfits[] = {
        {false, {}}, {true, {{4, 577}, {7, 1011}, {0, 579}, {3, 1387}}},
        {false, {{0, 1163}, {1, 1007}, {4, 1127}, {7, 1079}, {5, 1201}, {3, 1333}, {10, 4131}, {6, 0}, {8, 0}, {11, 0}}},
        {false, {{4, 1135}, {7, 1099}, {3, 861}, {9, 1065}, {10, 1061}}},
        {true, {{4, 1127}, {7, 1093}, {3, 1319}, {1, 1023}, {6, 0}}}};
    int wrong = 0, sum[3] = {0, 0, 0};
    const int COLUMN = 90;
    SoftwareSprite sheet(COLUMN * 15, 560);
    sheet.makeTarget(client);
    std::fill(sheet.pixels.begin(), sheet.pixels.end(), 0x606858);
    int column = 0;
    for (const Outfit& outfit : outfits) {
        PlayerAppearance::Parts parts = PlayerAppearance::usualParts(client, outfit.female);
        for (const auto& one : outfit.worn) parts[one.first] = one.second == 0 ? 0 : OBJ | one.second;
        PlayerAppearance look;
        look.set(client, {{3, 7, 11, 2, 1}}, -1, outfit.female, parts, -1);
        for (int kind = 0; kind < 3; kind++) {
            BodyPose pose;
            pose.isFar = kind == 2;
            client.simpleModels.isOn = kind > 0;
            client.playerModels.clear();
            Ref<Model> body;
            for (int i = 0; i < 100 && body == nullptr; i++) body = look.getBodyModel(client, pose);
            if (body == nullptr) { wrong++; continue; }
            sum[kind] += body->triangleCount;
            for (int row = 0; row < 4; row++) {
                const Ref<SeqType> walk = client.seqTypes.get(819);
                if (row == 1 || row == 3) { pose.action.seq = walk.get(); pose.action.frame = row * 2; pose.action.nextFrame = -1; }
                else pose.action.seq = nullptr;
                const Ref<Model> drawn = look.getBodyModel(client, pose);
                client.raster.setClip(column * COLUMN, row < 2 ? row * 200 : 400 + (row - 2) * 80, (column + 1) * COLUMN, row < 2 ? (row + 1) * 200 : 480 + (row - 2) * 80);
                client.rasteriser.prepare();
                client.rasteriser.resetCenter();
                const int distance = row < 2 ? 600 : 1900;
                drawn->draw(client, 1800, 0, 128, 0, 100 + (MathUtils::sin.at(128) * distance >> 16), MathUtils::cos.at(128) * distance >> 16, -1);
            }
            column++;
        }
    }
    client.simpleModels.isOn = false;
    client.playerModels.clear();
    // And all kinds of models
    Js5& archive = *client.interfaces.modelProvider;
    int tried = 0;
    for (int id = 0; id < archive.capacity(); id += 7) {
        const Ref<RawModel> model = RawModel::create(archive, id);
        if (model == nullptr || model->triangleCount == 0) continue;
        tried++;
        for (const int percent : {30, 0}) {
            const Ref<RawModel> less = SimpleModel::make(*model, percent);
            const auto at = [](const Mesh& mesh, int i) { return std::array<int, 3>{{mesh.vertexX.at(i), mesh.vertexY.at(i), mesh.vertexZ.at(i)}}; };
            std::set<std::array<int, 3>> places;
            for (int i = 0; i < model->vertexCount; i++) places.insert(at(*model, i));
            bool isGood = less->triangleCount <= model->triangleCount && less->vertexCount <= model->vertexCount;
            for (int i = 0; i < less->vertexCount; i++) isGood = isGood && places.count(at(*less, i)) == 1;
            for (int i = 0; i < less->triangleCount; i++)
                for (const int corner : {less->triangleA.at(i), less->triangleB.at(i), less->triangleC.at(i)}) isGood = isGood && corner < less->vertexCount;
            if (!isGood || less->triangleA.length() != less->triangleCount || less->triangleColors.length() != less->triangleCount) wrong++;
            less->createModel(client, 64, 850, -30, -50, -30);
        }
    }
    if (tried < 100) wrong++;

    if (!images.empty()) {
        std::FILE* const f = std::fopen((images + "/simple.ppm").c_str(), "wb");
        std::fprintf(f, "P6\n%d %d\n255\n", sheet.width, sheet.height);
        for (int pixel : sheet.pixels) for (int shift : {16, 8, 0}) std::fputc(pixel >> shift & 0xFF, f);
        std::fclose(f);
    }
    client.raster.frameBuffer->makeTarget();
    client.rasteriser.prepare();
    client.rasteriser.resetCenter();
    const bool isRight = wrong == 0 && sum[2] < sum[1] && sum[1] < sum[0] && sum[2] * 100 < sum[0] * 50;
    if (!isRight) failures++;
    std::printf("%s simple models: %d near and %d far for %d; %d others, %d wrong\n", isRight ? "ok  " : "FAIL", sum[1], sum[2], sum[0], tried, wrong);
}

void testKeptArea() {
    Client& client = theClient();
    SoftwareSprite picture(40, 30);
    Random random(6);
    for (int& pixel : picture.pixels) pixel = random.nextInt(1 << 24);
    const Array<int> before = picture.pixels.clone();
    UniqueArray<int> starts(20), widths(20);
    for (int i = 0; i < 20; i++) { starts[i] = i % 5; widths[i] = i == 7 ? 0 : 10 + i; }
    picture.makeTarget(client);
    KeptArea kept;
    kept.keep(client.raster, 4, 9, starts, widths, 20);
    std::fill(picture.pixels.begin(), picture.pixels.end(), -1);
    kept.show(client.raster, 4, 9, starts, widths, 20);
    client.raster.frameBuffer->makeTarget();
    bool isRight = true;
    for (int y = 0; y < 30; y++)
        for (int x = 0; x < 40; x++) {
            const int row = y - 9;
            const bool isIn = row >= 0 && row < 20 && x >= 4 + starts[row] && x < 4 + starts[row] + widths[row];
            isRight = isRight && picture.pixels[y * 40 + x] == (isIn ? before[y * 40 + x] : -1);
        }
    if (!isRight) failures++;
    std::printf("%s kept area\n", isRight ? "ok  " : "FAIL");
}

void testSmallPicture() {
    Client& client = theClient();
    const int SIZE = 128, BORDER = 16, SHOWN = 90;
    SoftwareSprite whole(SIZE, SIZE);
    Random random(5);
    for (int y = BORDER; y < SIZE - BORDER; y++)
        for (int x = BORDER; x < SIZE - BORDER; x++) whole.pixels[y * SIZE + x] = random.nextInt(1 << 24);
    const SmallPicture small(whole, BORDER);
    UniqueArray<int> starts(SHOWN), widths(SHOWN);
    std::fill(widths.begin(), widths.end(), SHOWN);
    SoftwareSprite expected(SHOWN, SHOWN), found(SHOWN, SHOWN);
    int most = 0;
    for (int angle = 0; angle < 2048; angle += 97) {
        expected.makeTarget(client);
        whole.renderRotated(client, 0, 0, SHOWN, SHOWN, 60, 70, angle, 200 + angle / 16, starts, widths);
        found.makeTarget(client);
        small.renderRotated(client, 0, 0, SHOWN, SHOWN, 60, 70, angle, 200 + angle / 16, starts, widths);
        for (int i = 0; i < SHOWN * SHOWN; i++)
            for (int shift = 0; shift <= 16; shift += 8) most = std::max(most, std::abs((expected.pixels[i] >> shift & 0xFF) - (found.pixels[i] >> shift & 0xFF)));
    }
    client.raster.frameBuffer->makeTarget();
    const bool isRight = most > 0 && most <= 5;
    if (!isRight) failures++;
    std::printf("%s small picture: %d of 255 off at most\n", isRight ? "ok  " : "FAIL", most);
}

// Not in the original: ChipFiller on what can be worked out by hand.
void testChipFiller() {
    const int SIZE = 64;
    int wrong = 0;
    const auto expect = [&wrong](bool isRight, const char* what) {
        if (!isRight) wrong++, std::printf("FAIL chip: %s\n", what);
    };
    std::vector<int> pixels(SIZE * SIZE, 0), palette(65536);
    for (int i = 0; i < 65536; i++) palette[i] = i;
    const ChipFiller::Picture picture = {pixels.data(), SIZE, SIZE, SIZE, SIZE / 2, SIZE / 2};
    const auto at = [&](int x, int y) { return pixels[y * SIZE + x]; };
    ChipFiller chip;
    const ChipFiller::Texture none;
    // Two halves of a square that is larger than the picture, and than the chip's reach
    const int far0 = -9000, far1 = 9000;
    chip.fill(picture, {TriangleList::FLAT, 0, {{far0, far0, 0}, {far0, far1, 0}, {far1, far1, 0}}, 0x204060, 0, {}, {}, {}, false, 0}, none, palette);
    chip.fill(picture, {TriangleList::FLAT, 0, {{far0, far0, 0}, {far1, far1, 0}, {far1, far0, 0}}, 0x204060, 0, {}, {}, {}, false, 0}, none, palette);
    expect(std::count(pixels.begin(), pixels.end(), 0x204060) == SIZE * SIZE && chip.pixels == SIZE * SIZE, "every pixel once");
    expect(chip.cut == 2, "cut at the chip's reach");
    chip.fill(picture, {TriangleList::FLAT, 128, {{0, 0, 0}, {0, 200, 0}, {200, 0, 0}}, 0x60A0E0, 0, {}, {}, {}, false, 0}, none, palette);
    expect(at(10, 10) == 0x4070A0, "half see-through");
    chip.fill(picture, {TriangleList::SHADED, 0, {{0, 0, 0}, {0, 64, 0}, {64, 0, 128}}, 0, 0, {}, {}, {}, false, 0}, none, palette);
    expect(at(0, 0) == 0 && std::abs(at(32, 10) - 64) <= 1, "mixes the corners");
    // A texture that lies just in front of the camera, each texel on one pixel
    std::vector<int> texels(SIZE * SIZE);
    for (int i = 0; i < SIZE * SIZE; i++) texels[i] = (i % SIZE) << 16 | (i / SIZE) << 8;
    ChipFiller::Texture texture;
    texture.texels = texels.data();
    texture.size = SIZE;
    const TriangleList::Triangle flat = {TriangleList::MODEL_TEXTURE, 0, {{0, 0, 128}, {0, 128, 128}, {128, 0, 128}}, 0, 0, {-32, -32, 512}, {32, -32, 512}, {-32, 32, 512}, false, 0};
    chip.fill(picture, flat, texture, palette);
    int differing = 0;
    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE; x++) differing += std::abs((at(x, y) >> 16) - x) > 1 || std::abs((at(x, y) >> 8 & 0xFF) - y) > 1;
    expect(differing <= SIZE * 2, "a texture in its place");  // it may begin again at an edge
    failures += wrong;
    if (wrong == 0) std::printf("ok   chip\n");
}

int run(int argc, char** argv) {
    bool asChip = false;  // only for looking at the pictures, which differ
    bool isListed = false;  // the triangles go by way of a TriangleList, as on a console
    bool isNear = false;  // only the objects near the camera have models, as on a console
    if (argc < 3) {
        std::fprintf(stderr, "usage: %s <cache dir> <golden.txt> [--hd] [--game] [--near] [--list] [--time <frames>] [<image dir>]\n", argv[0]);
        return 2;
    }
    const bool compares = std::string(argv[2]) != "-";
    if (compares) golden.open(argv[2], std::ios::binary);
    if (compares && !golden) { std::fprintf(stderr, "cannot open %s\n", argv[2]); return 2; }
    bool hd = false;
    double totalMs = 0;
    int damageSeed = 0, damageSessions = 0;
    int timed = 0;  // how often to draw each view, only to see how long it takes
    std::string images;
    for (int i = 3; i < argc; i++) {
        if (std::string(argv[i]) == "--hd") hd = true;
        else if (std::string(argv[i]) == "--game") game = true;
        else if (std::string(argv[i]) == "--near") isNear = true;
        else if (std::string(argv[i]) == "--list") isListed = true;
        else if (std::string(argv[i]) == "--chip") isListed = asChip = true;
        else if (std::string(argv[i]) == "--time" && i + 1 < argc) timed = std::atoi(argv[++i]);
        else if (std::string(argv[i]) == "--damage" && i + 2 < argc) {
            damageSeed = std::atoi(argv[++i]);
            damageSessions = std::atoi(argv[++i]);
        } else if (std::string(argv[i]) == "--damage-cache" && i + 1 < argc) {
            cacheDamageRarity = std::atoi(argv[++i]);
        } else if (std::string(argv[i]) == "--smaa") platform::Smaa::setPreset(platform::Smaa::HIGH);
        else images = argv[i];
    }

    rt4::setUpClient();
    theClient().config.keepsMistakes = true;  // the recorded results have them
    theClient().nearModels.isWanted = isNear;
    theClient().rasteriser.usesList = isListed;
    theClient().rasteriser.fillsAsChip = asChip;

    diskCache.open(argv[1]);
    Borrowed<Js5> a[29];
    if (game) {
        for (int i = 0; i <= 28; i++) a[i] = js5(i);
        for (int i = 0; i < Archives::COUNT; i++) theClient().archives.all[i] = a[i];
        W = 765;
        H = 503;
        theClient().canvasWidth = W;
        theClient().canvasHeight = H;
    } else {
        for (int i : {0, 1, 2, 5, 7, 8, 9, 13, 16, 17, 18, 19, 20, 21, 22, 26}) a[i] = js5(i);
    }

    if (!game) {
    theClient().floTypes.init(a[2]);
    theClient().fluTypes.init(a[2]);
    theClient().locTypes.init(a[16], a[7]);
    theClient().npcTypes.init(a[7], a[18]);
    theClient().objTypes.init(a[19], nullptr, a[7]);
    theClient().seqTypes.init(a[1], a[20], a[0]);
    theClient().basTypes.init(a[2]);
    theClient().spotAnimTypes.init(a[7], a[21]);
    theClient().varbitTypes.init(a[22]);
    theClient().varpTypes.init(a[2]);
    theClient().lightTypes.init(a[2]);
    theClient().idkTypes.init(a[7], a[2]);
    theClient().equipment.init();
    }
    theClient().playerModels.useColorsOf(0);
    for (int i = 0; i < 4; i++) theClient().pathFinder.collisionMaps[i] = makeOwned<CollisionMap>(104, 104);
    Array<int> pixels(W * H);
    theClient().raster.setSize(pixels, W, H);
    if (game) rt4::seedRandomDouble(529LL);
    if (hd) initGl(a[8], a[13]);
    if (game) {
        theClient().raster.frameBuffer = makeOwned<FrameBuffer>(theClient(), pixels, W, H);
        if (!hd) {
            theClient().sprites.init(a[8]);
            theClient().fonts.init(a[8]);
            theClient().fonts.load(a[8], a[13]);
            theClient().sprites.load(a[8]);
        }
        initLists(a);
        theClient().equipment.init();
    }

    bool textures = theClient().preferences.highDetailTextures, groundTextures = theClient().preferences.manyGroundTextures;
    bool decor = theClient().preferences.showGroundDecorations;
    int shadows = theClient().preferences.sceneryShadowsType;
    bool lighting = theClient().preferences.highDetailLighting, water = theClient().preferences.highWaterDetail;
    bool characterShadows = theClient().preferences.characterShadowsOn;
    for (const Pass& pass : PASSES) {
        std::string name = pass.name;
        int zoneX = pass.zoneX, zoneY = pass.zoneY;
        bool low = pass.low;
        theClient().preferences.highDetailTextures = low ? false : textures;
        theClient().preferences.manyGroundTextures = low ? false : groundTextures;
        theClient().preferences.showGroundDecorations = low ? false : decor;
        theClient().preferences.sceneryShadowsType = low ? 0 : shadows;
        theClient().preferences.characterShadowsOn = !low && characterShadows;
        theClient().preferences.highDetailLighting = !low && lighting;
        theClient().preferences.highWaterDetail = !low && water;
        check("pass " + name + " zone=" + std::to_string(zoneX) + "," + std::to_string(zoneY) + " low=" + (low ? "true" : "false") + (hd ? " hd" : ""));

        if (timed > 0) theClient().cycle = 0;  // or what was built before the clock is set back would start in the future
        clearCaches();
        theClient().rasteriser.textures = makeOwned<Textures>(theClient(), a[9], a[26], a[8], 20, !theClient().preferences.highDetailTextures);
        if (hd) theClient().rasteriser.textures->setCapacity(200);
        rt4::seedRandomDouble(530LL);
        theClient().rasteriser.setBrightness(hd && theClient().preferences.highDetailLighting ? 0.7f : 0.8f);

        theClient().scene.centralZoneX = zoneX;
        theClient().scene.centralZoneY = zoneY;
        theClient().scene.centralPlane = 0;
        theClient().camera.originX = (zoneX - 6) * 8;
        theClient().camera.originY = zoneY * 8 - 48;
        Array<int> zeroKey(4);
        theClient().mapLoader.regions.assign(4, MapLoader::Region());
        int r = 0;
        for (int rx = (zoneX - 6) / 8; rx <= (zoneX + 6) / 8; rx++) {
            for (int ry = (zoneY - 6) / 8; ry <= (zoneY + 6) / 8; ry++) {
                MapLoader::Region& region = theClient().mapLoader.regions[r];
                region.x = rx;
                region.y = ry;
                int m = a[5]->getGroupId(javaText("m" + std::to_string(rx) + "_" + std::to_string(ry)));
                int l = a[5]->getGroupId(javaText("l" + std::to_string(rx) + "_" + std::to_string(ry)));
                region.ground.data = m == -1 ? Array<int8_t>() : a[5]->fetchFile(m, 0);
                region.locs.data = l == -1 ? Array<int8_t>() : a[5]->fetchFile(l, 0, zeroKey);
                Array<int8_t> md = region.ground.data, ld = region.locs.data;
                check("region " + std::to_string(rx) + "_" + std::to_string(ry) + " m=" + std::to_string(md == nullptr ? -1 : md.length())
                      + " l=" + std::to_string(ld == nullptr ? -1 : ld.length()));
                if (hd) {
                    int um = a[5]->getGroupId(javaText("um" + std::to_string(rx) + "_" + std::to_string(ry)));
                    int ul = a[5]->getGroupId(javaText("ul" + std::to_string(rx) + "_" + std::to_string(ry)));
                    region.underwaterGround.data = um == -1 ? Array<int8_t>() : a[5]->fetchFile(um, 0);
                    region.underwaterLocs.data = ul == -1 ? Array<int8_t>() : a[5]->fetchFile(ul, 0);
                    Array<int8_t> umd = region.underwaterGround.data, uld = region.underwaterLocs.data;
                    check("underwater " + std::to_string(rx) + "_" + std::to_string(ry) + " m=" + std::to_string(umd == nullptr ? -1 : umd.length())
                          + " l=" + std::to_string(uld == nullptr ? -1 : uld.length()));
                }
                r++;
            }
        }

        theClient().scene.lightnessJitter = 0;
        theClient().scene.hueJitter = 0;
        bool underwater = false;
        if (hd && theClient().preferences.highWaterDetail) {
            for (int i = 0; i < 4; i++) {
                if (theClient().mapLoader.regions[i].underwaterLocs.data != nullptr || theClient().mapLoader.regions[i].underwaterGround.data != nullptr) underwater = true;
            }
        }
        rt4::seedRandomDouble(530LL);
        theClient().scene.init(hd ? GlobalConfig::TILE_DISTANCE : 25, underwater);
        for (int i = 0; i < 4; i++) theClient().pathFinder.collisionMaps[i]->clear();
        for (int i = 0; i < 4; i++)
            for (int x = 0; x < 104; x++)
                for (int y = 0; y < 104; y++) theClient().scene.renderFlags.at(i, x, y) = 0;
        if (hd) {
            theClient().shadowMap.clear();
            theClient().lights.clear();
            theClient().atmosphere.clearEnvironments();
        }
        const std::unique_ptr<Terrain> terrain(new Terrain(theClient(), false));
        theClient().mapLoader.readGround(*terrain);
        if (hd) theClient().atmosphere.setLightPosition(PLAYERS[0][1] >> 3, PLAYERS[0][2] >> 3);
        theClient().mapLoader.readLocs(*terrain);
        check("loaded heights=" + hash3(theClient().scene.surface.heights) + " flags=" + hash3(theClient().scene.renderFlags)
              + " overlays=" + hashGround(*terrain, &GroundLevel::overlay) + " underlays=" + hashGround(*terrain, &GroundLevel::underlay));
        terrain->build();
        if (hd) theClient().lights.build();
        theClient().scene.setBaseLevel(theClient().scene.allLevelsAreVisible() ? 0 : theClient().scene.firstVisibleLevel);
        if (underwater) {
            theClient().scene.setUnderwater(true);
            const std::unique_ptr<Terrain> bed(new Terrain(theClient(), true));
            theClient().mapLoader.readGround(*bed);
            theClient().mapLoader.readLocs(*bed);
            bed->build();
            theClient().scene.setUnderwater(false);
        }
        if (hd) theClient().shadowMap.setGround(theClient().scene.tileHeights()[0]);
        uint64_t col = FNV0;
        for (int i = 0; i < 4; i++) {
            const Grid<int>& f = theClient().pathFinder.collisionMaps[i]->flags;
            for (int x = 0; x < f.width(); x++)
                for (int y = 0; y < f.length(); y++) col = fnv(col, f.at(x, y));
        }
        check("built firstVisibleLevel=" + std::to_string(theClient().scene.firstVisibleLevel) + " heights=" + hash3(theClient().scene.surface.heights)
              + " collision=" + std::to_string((long long)col) + " sceneryLen=" + std::to_string(theClient().scene.movingCount())
              + " occluders=" + std::to_string(theClient().occlusion.count())
              + " jitter=" + std::to_string(theClient().scene.lightnessJitter) + "," + std::to_string(theClient().scene.hueJitter)
              + " rng=" + std::to_string((long long)rt4::bitsOf(rt4::randomDouble())));

        for (int i = 0; i < theClient().npcs.size; i++) theClient().npcs.npcs[theClient().npcs.ids[i]] = nullptr;
        theClient().npcs.size = 0;
        for (int n = 0; n < (int)(sizeof NPCS / sizeof NPCS[0]); n++) {
            const int* spec = NPCS[n];
            Ref<Npc> npc = makeRef<Npc>();
            theClient().npcs.npcs[n] = npc;
            theClient().npcs.ids[theClient().npcs.size++] = n;
            npc->lastSeenLoop = theClient().cycle;
            npc->setType(theClient().npcTypes.get(spec[0]));
            npc->targetAngle = npc->currentAngle = PathingEntity::ANGLES[spec[3]];
            npc->turnSpeed = npc->type->rotationspeed;
            npc->teleport(theClient(), spec[1], spec[2], true);
            int idle = npc->getBasType(theClient())->idle;
            int frames = 0;
            if (idle != -1) {
                Ref<SeqType> seq = theClient().seqTypes.get(idle);
                frames = seq->frames.empty() ? 0 : seq->frames.length();
                if (frames > 0) {
                    npc->movement.id = idle;
                    npc->movement.frame = spec[4] % frames;
                    npc->movement.nextFrame = (spec[4] + 1) % frames;
                    npc->movement.time = 1;
                }
            }
            check("npc " + std::to_string(spec[0]) + " " + (npc->type->name == nullptr ? std::string("null") : npc->type->name.toUtf8())
                  + " size=" + std::to_string(npc->type->size) + " bas=" + std::to_string(npc->basTypeId) + " idle=" + std::to_string(idle)
                  + " frames=" + std::to_string(frames) + " at=" + std::to_string(npc->xFine) + "," + std::to_string(npc->yFine));
        }

        for (int i = 0; i < theClient().players.size; i++) theClient().players.players[theClient().players.ids[i]] = nullptr;
        theClient().players.size = 0;
        for (int n = 0; n < (int)(sizeof PLAYERS / sizeof PLAYERS[0]); n++) {
            const int* spec = PLAYERS[n];
            Ref<Player> player = makeRef<Player>();
            theClient().players.players[spec[0]] = player;
            if (spec[0] == 2047) theClient().players.self = player;
            else theClient().players.ids[theClient().players.size++] = spec[0];
            player->lastSeenLoop = theClient().cycle;
            player->teleport(theClient(), spec[1], spec[2], true);
            Buffer look = appearance(spec, PLAYER_ITEMS[n]);
            player->decodeAppearance(theClient(), look);
            player->targetAngle = player->currentAngle = PathingEntity::ANGLES[spec[3]];
            int idle = player->getBasType(theClient())->idle;
            int frames = 0;
            if (idle != -1) {
                Ref<SeqType> seq = theClient().seqTypes.get(idle);
                frames = seq->frames.empty() ? 0 : seq->frames.length();
                if (frames > 0) {
                    player->movement.id = idle;
                    player->movement.frame = spec[8] % frames;
                    player->movement.nextFrame = (spec[8] + 1) % frames;
                    player->movement.time = 1;
                }
            }
            int actionFrames = 0;
            if (spec[7] != -1) {
                Ref<SeqType> seq = theClient().seqTypes.get(spec[7]);
                actionFrames = seq->frames.empty() ? 0 : seq->frames.length();
                if (actionFrames > 0) {
                    player->action.id = spec[7];
                    player->action.frame = spec[8] % actionFrames;
                    player->action.nextFrame = (spec[8] + 1) % actionFrames;
                    player->action.delay = 0;
                    player->action.time = 1;
                }
            }
            check("player " + std::to_string(spec[0]) + " " + (player->username == nullptr ? std::string("null") : player->username.toUtf8())
                  + " size=" + std::to_string(player->getSize(theClient())) + " bas=" + std::to_string(player->basTypeId) + " idle=" + std::to_string(idle)
                  + " frames=" + std::to_string(frames) + " action=" + std::to_string(spec[7]) + " frames=" + std::to_string(actionFrames)
                  + " hash=" + std::to_string(player->appearance->getAppearanceHash(theClient())) + " at=" + std::to_string(player->xFine) + ","
                  + std::to_string(player->yFine));
        }

        theClient().cycle = 0;
        theClient().effects.clear();
        for (const auto& spec : PROJECTILES) {
            int srcX = spec[1] * 128 + 64, srcY = spec[2] * 128 + 64, dstX = spec[3] * 128 + 64, dstY = spec[4] * 128 + 64;
            theClient().effects.shoot(spec[0], spec[8], spec[9], {srcX, srcY, spec[6], spec[11], spec[10], spec[5], spec[7]}, dstX, dstY);
            check("projectile " + std::to_string(spec[0]) + " seq=" + std::to_string(theClient().spotAnimTypes.get(spec[0])->seqId)
                  + " frames=" + std::to_string(seqFrames(theClient().spotAnimTypes.get(spec[0])->seqId)));
        }
        for (const auto& spec : TILE_SPOTANIMS) {
            theClient().effects.show(spec[0], theClient().user.plane, spec[1] * 128 + 64, spec[2] * 128 + 64, spec[3], spec[4]);
            check("spotanim " + std::to_string(spec[0]) + " seq=" + std::to_string(theClient().spotAnimTypes.get(spec[0])->seqId)
                  + " frames=" + std::to_string(seqFrames(theClient().spotAnimTypes.get(spec[0])->seqId)));
        }
        for (const auto& spec : ENTITY_SPOTANIMS) {
            Ref<PathingEntity> e = spec[0] >= 0 ? Ref<PathingEntity>(theClient().npcs.npcs[spec[0]]) : Ref<PathingEntity>(theClient().players.players[-spec[0] - 1]);
            int frames = seqFrames(theClient().spotAnimTypes.get(spec[1])->seqId);
            e->spot.id = spec[1];
            e->spot.start = theClient().cycle;
            e->spot.frame = frames == 0 ? 0 : spec[2] % frames;
            e->spot.nextFrame = frames == 0 ? -1 : (spec[2] + 1) % frames;
            e->spot.time = 1;
            e->spot.height = spec[3];
            check("entity spotanim " + std::to_string(spec[1]) + " frames=" + std::to_string(frames));
        }

        if (damageSessions > 0) {
            failures = 0;
            return runDamage(damageSeed, damageSessions, hd);
        }
        if (game) {
            runGame(name, hd, images, pixels);
            continue;
        }
        if (!hd && !theClient().nearModels.isOn()) {  // as MapLoader does: the pictures have to stay the same
            theClient().locModels.clear();
            theClient().scene.packModels();
            int packed = 0;
            for (int x = 0; x < SceneGraph::SIZE; x++) {
                for (int y = 0; y < SceneGraph::SIZE; y++) {
                    const Tile* const tile = theClient().scene.tiles().at(0, x, y).get();
                    for (int i = 0; tile != nullptr && i < tile->sceneryLen; i++) {
                        Ref<Entity>& entity = tile->scenery[i]->entity;
                        const Ref<Entity> before = entity;
                        const SoftwareModel* const model = dynamic_cast<const SoftwareModel*>(before.get());
                        if (model == nullptr || !model->isPacked()) continue;
                        // Every other one is unpacked again, as for one that a player carries. That has to look the same, too.
                        if (packed++ % 2 != 0) continue;
                        const Ref<SoftwareModel> unpacked = model->unpacked();
                        unpacked->translate(5, 6, 7);
                        unpacked->joinedWith(unpacked);
                        unpacked->translate(-5, -6, -7);
                        entity = unpacked;
                    }
                }
            }
            if (packed == 0) throw Error("No packed models in " + name);
        }
        if (isNear) {
            for (int x = 0; x < SceneGraph::SIZE; x++) {
                for (int y = 0; y < SceneGraph::SIZE; y++) {
                    const Tile* const tile = theClient().scene.tiles().at(0, x, y).get();
                    for (int i = 0; tile != nullptr && i < tile->sceneryLen; i++) {
                        if (tile->scenery[i]->isLoc() && dynamic_cast<const Mesh*>(tile->scenery[i]->entity.get()) != nullptr) throw Error("A model from the start in " + name);
                    }
                }
            }
        }
        for (int v = 0; v < (int)(sizeof VIEWS / sizeof VIEWS[0]); v++) {
            const int* view = VIEWS[v];
            int camX = view[0] * 128 + 64, camY = view[1] * 128 + 64;
            int camZ = theClient().scene.getTileHeight(0, camX, camY) - view[2];
            if (isNear) {
                theClient().memoryMeter.trimAt = 0;
                Caches::keepSmall(theClient());  // as on a console, where it comes every few seconds
                // All others go, and these come back from the middle on, so that most touch some that are there already.
                const int tileX = view[0], tileY = view[1];
                theClient().nearModels.prepare(tileX < 52 ? SceneGraph::SIZE - 1 : 0, tileX < 52 ? SceneGraph::SIZE : 1, 0, 1);
                for (int reach = 1; reach < 25; reach += 3) {
                    theClient().nearModels.prepare(std::max(tileX - reach, 0), std::min(tileX + reach, (int)SceneGraph::SIZE), std::max(tileY - reach, 0), std::min(tileY + reach, (int)SceneGraph::SIZE));
                }
            }
            const auto drawView = [&] {
                theClient().crowd.begin();
                theClient().crowd.addSelf();
                theClient().crowd.addNpcs(true);
                theClient().crowd.addPlayers();
                theClient().crowd.addNpcs(false);
                theClient().cycle += 3;
                theClient().gameLoop.undrawnCycles = 3;
                theClient().effects.addProjectilesToScene(theClient().gameLoop.undrawnCycles);
                theClient().effects.addSpotsToScene(theClient().gameLoop.undrawnCycles);
                if (hd) {
                    theClient().gameView.fit(0, 0, W, H, true);
                    int left = theClient().gameView.x, top = theClient().gameView.y;
                    int width = theClient().gameView.width, height = theClient().gameView.height;
                    theClient().glRaster.setClip(left, top, left + width, top + height);
                    theClient().gl.setupPerspectiveView(left, top, width, height, width / 2 + left, top + height / 2, (float)view[3] * 0.17578125f,
                                                     (float)view[4] * 0.17578125f, theClient().gameView.zoom, theClient().gameView.zoom, theClient().preferences.viewDistance());
                    theClient().gl.restoreLighting();
                    theClient().gl.setDepthTestEnabled(true);
                    theClient().gl.setFogEnabled(true);
                    int fog = theClient().atmosphere.update(theClient().gameLoop.undrawnCycles, theClient().players.self->steps[0].x >> 3, theClient().players.self->steps[0].y >> 3, theClient().preferences.brightness);
                    theClient().lights.animate(theClient().cycle, !theClient().preferences.flickeringEffectsOn);
                    theClient().gl.clearColorAndDepthBuffers(fog);
                    theClient().materials.setCamera(view[3], view[4], camX, camY, camZ);
                    theClient().gl.animationClock = theClient().cycle;
                    theClient().sceneRenderer.draw({camX, camY, camZ, view[3], view[4]}, camX >> 7, camY >> 7);
                    theClient().lights.turnOff();
                    theClient().materials.setCamera(0, 0, 0, 0, 0);
                    theClient().scene.removeMoving();
                } else {
                    theClient().raster.setClip(0, 0, W, H);
                    theClient().rasteriser.prepare();
                    theClient().raster.fillRect(0, 0, W, H, 0);
                    theClient().sceneRenderer.draw({camX, camY, camZ, view[3], view[4]}, camX >> 7, camY >> 7);
                    theClient().scene.removeMoving();
                }
            };
            if (timed > 0) {
                drawView();  // loads what it shows
                if (hd) readPixels(pixels);
                const auto start = std::chrono::steady_clock::now();
                for (int i = 0; i < timed; i++) drawView();
                if (hd) readPixels(pixels);
                const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count() / timed;
                std::printf("time %s view %d: %.3f ms\n", name.c_str(), v, ms);
                totalMs += ms;
                continue;
            }
            drawView();
            if (hd) readPixels(pixels);
            theClient().rasteriser.textures->scroll(theClient().gameLoop.undrawnCycles);
            uint64_t h = FNV0;
            for (int i = 0; i < pixels.length(); i++) h = fnv(h, pixels[i]);
            check("view " + std::to_string(v) + " cam=" + std::to_string(camX) + "," + std::to_string(camY) + "," + std::to_string(camZ)
                  + " pitch=" + std::to_string(view[3]) + " yaw=" + std::to_string(view[4]) + " pixels=" + std::to_string((long long)h));
            if (!images.empty()) writePpm(images + "/" + (hd ? "hd-" : "") + name + "-view" + std::to_string(v) + ".ppm", pixels);
        }
        if (isNear && (theClient().nearModels.made < 20 || theClient().nearModels.dropped < 20)) throw Error("Few models were made or dropped in " + name);
        if (isNear) std::printf("near: %d blocks made, %d dropped\n", theClient().nearModels.made, theClient().nearModels.dropped);
    }

    if (timed > 0) {
        std::printf("all views %.3f ms\n", totalMs);
        return 0;
    }
    std::string extra;
    if (std::getline(golden, extra) && !extra.empty()) {
        failures++;
        std::printf("golden file has more lines than the test produced\n");
    }
    if (isListed) {
        const Rasteriser::Counts& counts = theClient().rasteriser.counts;
        if (counts.triangles() == 0) throw Error("No triangles in a list");
        std::printf("list: %d triangles, %d lists, %d bytes, %d textures\n", counts.triangles(), counts.lists, counts.bytes, counts.textures);
    }
    std::printf("%d lines, %d differ\n", lineNo, failures);
    if (game) testPartAnimation();
    if (game) testPlayerLimit();
    if (game) testNpcLimit();
    if (game) testSmallPicture();
    if (game) testKeptArea();
    if (game && !hd) testSimpleModels(images);
    if (game && !hd) testSharedFrames();
    if (game && !hd) testSimpleNpcs(images);
    if (game && !hd) testSimpleScenery(images);
    if (game && !hd) testDecorations(images);
    if (game && !hd) testModelPool();
    if (game && !hd) testKeptModels();
    if (game) testLayerParts();
    if (game) testTriangleList();
    testChipDepths();
    if (game && !hd) testGroundBeforeSeeThrough();
    testViewMatrix();
    if (game) testChipFiller();
    return failures == 0 ? 0 : 1;
}

} // namespace

int main(int argc, char** argv) {
    beginDamageTest();
    int code;
    try {
        code = run(argc, argv);
    } catch (const std::exception& t) {
        std::printf("FATAL: %s\n", t.what());
        code = 1;
    }
    // Leave as the client does (platform::exit): a JVM runs no static destructors, and the GL caches'
    // finalizers would otherwise run after the lists they report to are gone
    std::fflush(stdout);
    quickExit(code);
}
