// Interfaces against tools/java-oracle/InterfaceOracle.java: each drawn as the top-level interface
// (layout, on-load CS2 scripts, animations, Cs1ScriptRunner's component drawing) with the software
// raster or, with --hd, GlRenderer into an offscreen framebuffer. Mirrors that program line for line.
//
//   test_interfaces <cache dir> <golden.txt> [--hd] [<image dir>]
//
// The HD golden (interfaces530-hd.txt) only holds for the GL driver that wrote it. With an image
// directory, writes every frame as [hd-]<interface>-<frame>.ppm.
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

#include "jvm/QuickExit.h"
#include "jvm/jvm.h"
#include "cache/BufferedFile.h"
#include "cache/Cache.h"
#include "cache/FileOnDisk.h"
#include "cache/Js5.h"
#include "cache/Js5Index.h"
#include "cache/Js5ResourceProvider.h"
#include "client/client.h"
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
#include "core/HashTable.h"
#include "core/JagString.h"
#include "graphics/Fonts.h"
#include "graphics/GlRaster.h"
#include "graphics/GlRenderer.h"
#include "graphics/Js5GlTextureProvider.h"
#include "graphics/MaterialManager.h"
#include "graphics/Rasteriser.h"
#include "graphics/SoftwareFont.h"
#include "graphics/SoftwareRaster.h"
#include "graphics/Sprites.h"
#include "net/LoginManager.h"
#include "script/ClientScript.h"
#include "script/ClientScriptList.h"
#include "script/Cs1ScriptRunner.h"
#include "script/ScriptRunner.h"
#include "ui/Component.h"
#include "ui/ComponentPointer.h"
#include "ui/InterfaceList.h"
#include "ui/SmaaMenu.h"
#include "world/Equipment.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "platform/jogl.h"

// after the port's headers: SDL_opengl.h brings in windows.h, whose macros clash with jext.h's names
#define SDL_MAIN_HANDLED
#define NOMINMAX
#include <SDL.h>
#include <SDL_opengl.h>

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

const int W = 765, H = 503;
bool hd = false;
JArray<int> pixels(W * H);

// InterfaceOracle.INTERFACES (the login screen goes first, by name)
const int INTERFACES[] = {149, 320, 387, 192, 271, 261, 464, 182, 137};
const int FRAMES = 3, CYCLES_PER_FRAME = 25;

// InterfaceOracle.initGl, with a hidden window's context and a framebuffer object of the frame size
void initGl() {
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
    SDL_Window* window = SDL_CreateWindow("test_interfaces", 0, 0, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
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
}

void readPixels() {
    typedef void(APIENTRY * Finish)();
    typedef void(APIENTRY * ReadPixels)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void*);
    static Finish finish = (Finish)SDL_GL_GetProcAddress("glFinish");
    static ReadPixels read = (ReadPixels)SDL_GL_GetProcAddress("glReadPixels");
    finish();
    std::vector<uint32_t> buf((size_t)W * H);
    read(0, 0, W, H, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, buf.data());
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) pixels[y * W + x] = (int)(buf[(size_t)(H - 1 - y) * W + x] & 0xFFFFFF);
}

void renderFrame() {
    ScriptRunner::forceRedrawAllRectangles();
    for (int i = 0; i < InterfaceList::rectangles; i++) {
        if (InterfaceList::rectangleDirty[i]) InterfaceList::rectangleRedraw[i] = true;
        InterfaceList::rectangleDirtySnapshot[i] = InterfaceList::rectangleDirty[i];
        InterfaceList::rectangleDirty[i] = false;
    }
    for (int i = 0; i < 100; i++) InterfaceList::rectangleRedraw[i] = true;
    InterfaceList::currentRenderLoop = client::loop;
    if (hd) {
        GlRaster::clear();
        ScriptRunner::glSceneNeedsRender = true;
    } else {
        SoftwareRaster::clear();
    }
    InterfaceList::viewportX = -1;
    InterfaceList::rectangles = 0;
    Cs1ScriptRunner::renderTopLevelInterface();
    if (hd) {
        GlRaster::resetClipRegion();
        readPixels();
    } else {
        SoftwareRaster::resetClip();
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
    SmaaMenu::enabled = true;
    InterfaceList::reset();
    for (auto& m : menus) {
        const std::string id = std::to_string(m.interfaceId);
        expect(InterfaceList::load(m.interfaceId), id + " loads");
        JArray<Ref<Component> > c = InterfaceList::components[m.interfaceId];
        expect(c.length() == m.files + m.added, id + " has " + std::to_string(c.length()) + " components");
        if (c.length() != m.files + m.added) continue;
        for (int i = 0; i < c.length(); i++) expect(c[i] != nullptr && c[i]->id == (m.interfaceId << 16) + i, id + ":" + std::to_string(i) + "'s id");
        expect(c[m.label]->text->strEquals(JagString::text("SMAA")), id + "'s label");
        Ref<ClientScript> s = SmaaMenu::script(m.refreshAll, ClientScriptList::decode(m.refreshAll));
        int original = 0, own = 0;
        for (int i = 0; i < s->opcodes.length(); i++) {
            if (s->opcodes[i] != 40) continue;
            if (s->intOperands[i] == m.refresh) original++;
            if (s->intOperands[i] > 0xFFFFFF) {
                own++;
                expect(ClientScriptList::get(s->intOperands[i]) != nullptr, id + "'s refresh script");
            }
        }
        expect(original == 0 && own == 1, id + "'s refresh calls the control's");
    }
    SmaaMenu::enabled = false;
}

int run(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: %s <cache dir> <golden.txt> [--hd] [<image dir>]\n", argv[0]);
        return 2;
    }
    dir = argv[1];
    golden.open(argv[2], std::ios::binary);
    if (!golden) { std::fprintf(stderr, "cannot open %s\n", argv[2]); return 2; }
    std::string images;
    for (int i = 3; i < argc; i++) {
        if (std::string(argv[i]) == "--hd") hd = true;
        else images = argv[i];
    }

    rt4::clinitAll();
    dat = open(dir + "/main_file_cache.dat2", 5200);
    Ref<BufferedFile> idx255 = open(dir + "/main_file_cache.idx255", 6000);
    master = jnew<Cache>(255, dat, idx255, 500000);
    Ref<Js5> a[29];
    for (int i = 0; i <= 28; i++) a[i] = js5(i);
    client::js5Archive0 = a[0]; client::js5Archive1 = a[1]; client::js5Archive2 = a[2]; client::js5Archive3 = a[3];
    client::js5Archive4 = a[4]; client::js5Archive5 = a[5]; client::js5Archive6 = a[6]; client::js5Archive7 = a[7];
    client::js5Archive8 = a[8]; client::js5Archive9 = a[9]; client::js5Archive10 = a[10]; client::js5Archive11 = a[11];
    client::js5Archive12 = a[12]; client::js5Archive13 = a[13]; client::js5Archive14 = a[14]; client::js5Archive15 = a[15];
    client::js5Archive16 = a[16]; client::js5Archive17 = a[17]; client::js5Archive18 = a[18]; client::js5Archive19 = a[19];
    client::js5Archive20 = a[20]; client::js5Archive21 = a[21]; client::js5Archive22 = a[22]; client::js5Archive23 = a[23];
    client::js5Archive24 = a[24]; client::js5Archive25 = a[25]; client::js5Archive26 = a[26]; client::js5Archive27 = a[27];

    GameShell::canvasWidth = W;
    GameShell::canvasHeight = H;
    SoftwareRaster::setSize(pixels, W, H);
    if (hd) initGl();
    Sprites::init(a[8]);
    Fonts::load(a[13], a[8]);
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
    Sprites::load(a[8]);
    Ref<Js5GlTextureProvider> textureProvider = jnew<Js5GlTextureProvider>(a[9], a[26], a[8], 20, !Preferences::highDetailTextures);
    Rasteriser::unpackTextures(textureProvider);
    if (hd) textureProvider->setCapacity(200);
    jvm::seedMathRandom(530LL);
    Rasteriser::setBrightness(0.7f);
    if (hd) MaterialManager::initNoiseTextures();
    LoginManager::loginScreenId = a[3]->getGroupId(JagString::text("loginscreen"));
    PlayerList::self = jnew<Player>();
    PlayerList::self->xFine = 3000;
    PlayerList::self->yFine = 3000;

    std::vector<int> ids;
    ids.push_back(LoginManager::loginScreenId);
    for (int id : INTERFACES) ids.push_back(id);
    for (int id : ids) {
        jvm::seedMathRandom(id);
        client::loop = 0;
        InterfaceList::topLevelInterface = -1;
        InterfaceList::openInterfaces = jnew<HashTable<ComponentPointer>>(8);
        InterfaceList::reset();
        InterfaceList::topLevelInterface = id;
        std::string result = "ok";
        try {
            InterfaceList::layoutTopLevel(false);
            ScriptRunner::forceRedrawAllRectangles();
            InterfaceList::runOnLoadScripts(id);
        } catch (const jvm::Throwable& t) {
            result = t.getClassName();
        }
        int count = InterfaceList::components[id] == nullptr ? -1 : InterfaceList::components[id].length();
        check("interface " + std::to_string(id) + " components=" + std::to_string(count) + " load=" + result);
        for (int f = 0; f < FRAMES; f++) {
            std::string r = "ok";
            try {
                for (int c = 0; c < (f == 0 ? 0 : CYCLES_PER_FRAME); c++) {
                    client::loop++;
                    InterfaceList::updateAnimations(id);
                }
                renderFrame();
            } catch (const jvm::Throwable& t) {
                r = t.getClassName();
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
    } catch (const jvm::Throwable& t) {
        std::printf("FATAL: %s\n", t.what());
        code = 1;
    }
    // Leave as the client does (platform::exit): a JVM runs no static destructors
    std::fflush(stdout);
    jvm::runBeforeQuickExit();
    std::_Exit(code);
}
