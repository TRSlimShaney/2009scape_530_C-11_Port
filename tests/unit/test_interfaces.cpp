// Interfaces against tools/java-oracle/InterfaceOracle.java: each drawn as the top-level interface
// (layout, on-load CS2 scripts, animations, InterfaceDrawing's component drawing) with the software
// raster or, with --hd, GlRenderer into an offscreen framebuffer. Mirrors that program line for line.
//
//   test_interfaces <cache dir> <golden.txt> [--hd] [<image dir>]
//
// The HD golden (interfaces530-hd.txt) only holds for the GL driver that wrote it. With an image
// directory, writes every frame as [hd-]<interface>-<frame>.ppm.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

#include "client/Archives.h"
#include "core/Array.h"
#include "core/QuickExit.h"
#include "../support/TheClient.h"
#include "../support/OriginalNames.h"
#include "core/Errors.h"
#include "cache/DiskCache.h"
#include "cache/Js5.h"
#include "cache/Js5Index.h"
#include "client/GameShell.h"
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
#include "config/Preferences.h"
#include "config/SeqTypeList.h"
#include "config/SpotAnimTypeList.h"
#include "config/StructTypeList.h"
#include "config/VarbitTypeList.h"
#include "config/VarpTypeList.h"
#include "core/Buffer.h"
#include "core/Text.h"
#include "graphics/Fonts.h"
#include "graphics/GlRaster.h"
#include "graphics/GlRenderer.h"
#include "graphics/Textures.h"
#include "graphics/Materials.h"
#include "graphics/Rasteriser.h"
#include "graphics/SoftwareFont.h"
#include "graphics/SoftwareRaster.h"
#include "graphics/Sprites.h"
#include "net/LoginManager.h"
#include "script/ClientScript.h"
#include "script/ClientScriptList.h"
#include "ui/InterfaceDrawing.h"
#include "ui/Component.h"
#include "ui/OpenInterfaces.h"
#include "ui/InterfaceList.h"
#include "ui/SmaaMenu.h"
#include "world/Equipment.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "platform/OpenGL.h"
#include "ui/GameView.h"
#include "ui/InterfaceLayout.h"
#include "ui/InterfaceAnimation.h"
#include "ui/ScreenAreas.h"

#define SDL_MAIN_HANDLED
#define NOMINMAX
#include <SDL.h>


using namespace rt4;

namespace {

DiskCache diskCache;

Borrowed<Js5> js5(int archive) { return diskCache.archive(archive); }

const uint64_t FNV0 = 0xcbf29ce484222325ULL;

uint64_t fnv(uint64_t h, int64_t v) {
    for (int i = 0; i < 8; i++) {
        h ^= ((uint64_t)v >> (8 * i)) & 0xFF;
        h *= 0x100000001b3ULL;
    }
    return h;
}

const int W = 765, H = 503;
bool hd = false;
Array<int> pixels(W * H);

// InterfaceOracle.INTERFACES (the login screen goes first, by name)
const int INTERFACES[] = {149, 320, 387, 192, 271, 261, 464, 182, 137};
const int FRAMES = 3, CYCLES_PER_FRAME = 25;

// InterfaceOracle.initGl, with a hidden window's context and a framebuffer object of the frame size
void initGl() {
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
    SDL_Window* window = SDL_CreateWindow("test_interfaces", 0, 0, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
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
}

void readPixels() {
    glFinish();
    std::vector<uint32_t> buf((size_t)W * H);
    glReadPixels(0, 0, W, H, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, buf.data());
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) pixels[y * W + x] = (int)(buf[(size_t)(H - 1 - y) * W + x] & 0xFFFFFF);
}

void renderFrame() {
    theClient().screenAreas.redrawAll();
    theClient().screenAreas.changeAll();
    if (hd) theClient().glRaster.clear();
    else theClient().raster.clear();
    theClient().interfaceDrawing.draw();
    if (hd) {
        theClient().glRaster.resetClip();
        readPixels();
    } else {
        theClient().raster.resetClip();
    }
}

void writePpm(const std::string& path) {
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return;
    std::fprintf(f, "P6\n%d %d\n255\n", W, H);
    std::vector<unsigned char> rgb((size_t)W * H * 3);
    for (int i = 0; i < W * H; i++) {
        rgb[(size_t)i * 3] = (unsigned char)(pixels[i] >> 16);
        rgb[(size_t)i * 3 + 1] = (unsigned char)(pixels[i] >> 8);
        rgb[(size_t)i * 3 + 2] = (unsigned char)pixels[i];
    }
    std::fwrite(rgb.data(), 1, rgb.size(), f);
    std::fclose(f);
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

// The port's own SMAA control (SmaaMenu.cpp) finds the options screens and scripts it knows in this
// cache, adds itself, and leaves the cache's components alone.
void checkSmaaMenu() {
    struct { int interfaceId, files, added, label, refreshAll, refresh; } menus[] = {{742, 97, 4, 97, 1845, 1118}, {744, 434, 8, 435, 1174, 1359}};
    auto expect = [](bool ok, const std::string& what) {
        if (ok) return;
        failures++;
        std::printf("SMAA control: %s\n", what.c_str());
    };
    theClient().smaaMenu.enabled = true;
    theClient().interfaces.reset();
    for (auto& m : menus) {
        const std::string id = std::to_string(m.interfaceId);
        expect(theClient().interfaces.load(m.interfaceId), id + " loads");
        Array<Ref<Component> > c = theClient().interfaces.components[m.interfaceId];
        expect(c.length() == m.files + m.added, id + " has " + std::to_string(c.length()) + " components");
        if (c.length() != m.files + m.added) continue;
        for (int i = 0; i < c.length(); i++) expect(c[i] != nullptr && c[i]->id == (m.interfaceId << 16) + i, id + ":" + std::to_string(i) + "'s id");
        expect(c[m.label]->text == "SMAA", id + "'s label");
        Ref<ClientScript> s = theClient().smaaMenu.script(m.refreshAll, theClient().scripts.decode(m.refreshAll));
        int original = 0, own = 0;
        for (int i = 0; i < s->opcodes.length(); i++) {
            if (s->opcodes[i] != 40) continue;
            if (s->intOperands[i] == m.refresh) original++;
            if (s->intOperands[i] > 0xFFFFFF) {
                own++;
                expect(theClient().scripts.get(s->intOperands[i]) != nullptr, id + "'s refresh script");
            }
        }
        expect(original == 0 && own == 1, id + "'s refresh calls the control's");
    }
    theClient().smaaMenu.enabled = false;
}

int run(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: %s <cache dir> <golden.txt> [--hd] [<image dir>]\n", argv[0]);
        return 2;
    }
    golden.open(argv[2], std::ios::binary);
    if (!golden) { std::fprintf(stderr, "cannot open %s\n", argv[2]); return 2; }
    std::string images;
    for (int i = 3; i < argc; i++) {
        if (std::string(argv[i]) == "--hd") hd = true;
        else images = argv[i];
    }

    rt4::setUpClient();
    diskCache.open(argv[1]);
    Borrowed<Js5> a[29];
    for (int i = 0; i <= 28; i++) a[i] = js5(i);
    for (int i = 0; i < Archives::COUNT; i++) theClient().archives.all[i] = a[i];

    theClient().canvasWidth = W;
    theClient().canvasHeight = H;
    theClient().raster.setSize(pixels, W, H);
    if (hd) initGl();
    theClient().sprites.init(a[8]);
    theClient().fonts.init(a[8]);
    theClient().fonts.load(a[8], a[13]);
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
    theClient().equipment.init();
    theClient().sprites.load(a[8]);
    theClient().rasteriser.textures = makeOwned<Textures>(theClient(), a[9], a[26], a[8], 20, !theClient().preferences.highDetailTextures);
    if (hd) theClient().rasteriser.textures->setCapacity(200);
    rt4::seedRandomDouble(530LL);
    theClient().rasteriser.setBrightness(0.7f);
    if (hd) theClient().materials.prepareNoise();
    theClient().login.loginScreenId = a[3]->getGroupId("loginscreen");
    theClient().players.self = makeRef<Player>();
    theClient().players.self->xFine = 3000;
    theClient().players.self->yFine = 3000;

    std::vector<int> ids;
    ids.push_back(theClient().login.loginScreenId);
    for (int id : INTERFACES) ids.push_back(id);
    for (int id : ids) {
        rt4::seedRandomDouble(id);
        theClient().cycle = 0;
        theClient().interfaces.topLevelInterface = -1;
        theClient().interfaces.openInterfaces.clear();
        theClient().interfaces.reset();
        theClient().interfaces.topLevelInterface = id;
        std::string result = "ok";
        try {
            InterfaceLayout::fitAll(theClient(), false);
            theClient().screenAreas.redrawAll();
            theClient().interfaces.runOnLoadScripts(id);
        } catch (const std::exception& t) {
            result = originalName(t);
        }
        int count = theClient().interfaces.components[id] == nullptr ? -1 : theClient().interfaces.components[id].length();
        check("interface " + std::to_string(id) + " components=" + std::to_string(count) + " load=" + result);
        for (int f = 0; f < FRAMES; f++) {
            std::string r = "ok";
            try {
                for (int c = 0; c < (f == 0 ? 0 : CYCLES_PER_FRAME); c++) {
                    theClient().cycle++;
                    InterfaceAnimation::update(theClient(), id);
                }
                renderFrame();
            } catch (const std::exception& t) {
                r = originalName(t);
            }
            uint64_t h = FNV0;
            for (int i = 0; i < pixels.length(); i++) h = fnv(h, pixels[i]);
            check("frame " + std::to_string(id) + "." + std::to_string(f) + " " + r + " pixels=" + std::to_string((long long)h));
            if (!images.empty()) writePpm(images + "/" + (hd ? "hd-" : "") + std::to_string(id) + "-" + std::to_string(f) + ".ppm");
        }
    }
    std::string extra;
    if (std::getline(golden, extra) && !extra.empty()) {
        failures++;
        std::printf("golden file has more lines than the test produced\n");
    }
    checkSmaaMenu();
    std::printf("%d lines, %d differ\n", lineNo, failures);
    return failures == 0 ? 0 : 1;
}

} // namespace

int main(int argc, char** argv) {
    int code;
    try {
        code = run(argc, argv);
    } catch (const std::exception& t) {
        std::printf("FATAL: %s\n", t.what());
        code = 1;
    }
    // Leave as the client does (platform::exit): a JVM runs no static destructors
    std::fflush(stdout);
    quickExit(code);
}
