// 2D drawing against tools/java-oracle/UiOracle.java: raster primitives, sprites and fonts drawn by
// the software raster (SD) or by GlRaster/GlSprite/GlFont into an offscreen framebuffer (--hd), one
// frame per case. Mirrors that program case for case.
//
//   test_ui <cache dir> <golden.txt> [--hd] [<image dir>]
//
// The HD golden (ui530-hd.txt) only holds for the GL driver that wrote it. With an image directory,
// writes every frame as [hd-]<case>.ppm.
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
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
#include "core/Buffer.h"
#include "core/JagString.h"
#include "graphics/Font.h"
#include "graphics/Fonts.h"
#include "graphics/GlRaster.h"
#include "graphics/GlRenderer.h"
#include "graphics/IndexedSprite.h"
#include "graphics/SoftwareFont.h"
#include "graphics/SoftwareRaster.h"
#include "graphics/Sprite.h"
#include "graphics/Sprites.h"
#include "../support/JavaText.h"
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

const int W = 512, H = 334;
const int BACKGROUND = 0x203040;

const char* const TEXTS[] = {
    "The quick brown fox jumps over the lazy dog 0123456789",
    "<col=ff0000>Red</col> and <col=00ff00>green</col> <u=ffffff>underlined</u> <str>struck</str>",
    "<img=0> image tag <img=1> and <shad=000000>shadowed</shad>",
    "A paragraph long enough to wrap over several lines of the box, to exercise line splitting and the alignment of every line.",
};

bool hd = false;
JArray<int> pixels(W * H);

// UiOracle.initGl, with a hidden window's context and a framebuffer object of the frame size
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
    SDL_Window* window = SDL_CreateWindow("test_ui", 0, 0, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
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

void fillRect(int x, int y, int w, int h, int color) {
    if (hd) GlRaster::fillRect(x, y, w, h, color);
    else SoftwareRaster::fillRect(x, y, w, h, color);
}

void fillRectAlpha(int x, int y, int w, int h, int color, int alpha) {
    if (hd) GlRaster::fillRectAlpha(x, y, w, h, color, alpha);
    else SoftwareRaster::fillRectAlpha(x, y, w, h, color, alpha);
}

void drawRect(int x, int y, int w, int h, int color) {
    if (hd) GlRaster::drawRect(x, y, w, h, color);
    else SoftwareRaster::drawRect(x, y, w, h, color);
}

void drawRectAlpha(int x, int y, int w, int h, int color, int alpha) {
    if (hd) GlRaster::drawRectAlpha(x, y, w, h, color, alpha);
    else SoftwareRaster::drawRectAlpha(x, y, w, h, color, alpha);
}

void drawHorizontalLine(int x, int y, int length, int color) {
    if (hd) GlRaster::drawHorizontalLine(x, y, length, color);
    else SoftwareRaster::drawHorizontalLine(x, y, length, color);
}

void drawVerticalLine(int x, int y, int length, int color) {
    if (hd) GlRaster::drawVerticalLine(x, y, length, color);
    else SoftwareRaster::drawVerticalLine(x, y, length, color);
}

void drawLine(int x1, int y1, int x2, int y2, int color) {
    if (hd) GlRaster::drawLine(x1, y1, x2, y2, color);
    else SoftwareRaster::drawLine(x1, y1, x2, y2, color);
}

void drawThickLine(int x1, int y1, int x2, int y2, int color, int width) {
    if (hd) GlRaster::drawThickLine(x1, y1, x2, y2, color, width);
    else SoftwareRaster::drawThickLine(x1, y1, x2, y2, color, width);
}

void setClip(int left, int top, int right, int bottom) {
    if (hd) GlRaster::setClip(left, top, right, bottom);
    else SoftwareRaster::setClip(left, top, right, bottom);
}

void resetClip() {
    if (hd) GlRaster::resetClipRegion();
    else SoftwareRaster::resetClip();
}

std::vector<std::string> names;
std::vector<std::function<void()> > draws;

void add(const std::string& name, std::function<void()> draw) {
    names.push_back(name);
    draws.push_back(draw);
}

void addSprite(const std::string& name, Ref<Sprite> s) {
    if (s == nullptr) return;
    add(name + "-render", [s] { s->render(40, 30); });
    add(name + "-alpha", [s] { s->renderAlpha(40, 30, 128); });
    add(name + "-resized", [s] { s->renderResized(20, 20, s->width * 3, s->height * 2); });
    add(name + "-resizedalpha", [s] { s->renderAlpha(20, 20, s->width * 2, s->height * 3, 96); });
    add(name + "-flip", [s] { s->renderHorizontalFlip(60, 40); });
    add(name + "-angled", [s] { s->renderAngled(100, 300, 4096, 120); });
    add(name + "-angledzoom", [s] { s->renderAngled(150, 1400, 8192, 200); });
    add(name + "-pixels", [s] { s->drawPixels(70, 50); });
    add(name + "-edges", [s] {
        s->render(-s->width / 2, -s->height / 2);
        s->render(W - s->width / 2, H - s->height / 2);
    });
}

void addIndexed(const std::string& name, Ref<IndexedSprite> s) {
    if (s == nullptr) return;
    add(name + "-transparent", [s] { s->renderTransparent(30, 25); });
    add(name + "-alpha", [s] { s->renderAlpha(30, 25, 100); });
}

void addFont(const std::string& name, Ref<Font> f) {
    for (int t = 0; t < (int)(sizeof TEXTS / sizeof TEXTS[0]); t++) {
        Ref<JagString> text = javaText(TEXTS[t]);
        std::string n = name + "-t" + std::to_string(t);
        add(n + "-left", [f, text] { f->renderLeft(text, 3, 20, 0xffff00, 0); });
        add(n + "-center", [f, text] { f->renderCenter(text, 256, 40, 0x00ffff, -1); });
        add(n + "-right", [f, text] { f->renderRight(text, 500, 60, 0xffffff, 0x123456); });
        add(n + "-wave", [f, text] { f->renderWave(text, 256, 80, 0xff8000, 7); });
        add(n + "-wave2", [f, text] { f->renderWave2(text, 256, 100, 0x80ff00, 13); });
        add(n + "-shake", [f, text] { f->renderShake(text, 256, 120, 0xff00ff, 5, 40); });
        add(n + "-box", [f, text] { f->drawInterfaceText(text, 20, 140, 300, 120, 0xffffff, 0, 0, 1, 1); });
        add(n + "-boxalpha", [f, text] { f->drawInterfaceText(text, 200, 150, 260, 150, 0xffc000, -1, 128, 2, 2); });
        add(n + "-paragraph", [f, text] { f->renderParagraphAlpha(text, 10, 200, 240, 120, 0x00ff80, 0, 0, 0, 14); });
        add(n + "-clipped", [f, text] {
            setClip(100, 30, 300, 70);
            f->renderLeft(text, 90, 50, 0xffffff, 0);
            resetClip();
        });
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

int run(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: %s <cache dir> <golden.txt> [--hd] [<image dir>]\n", argv[0]);
        return 2;
    }
    dir = argv[1];
    std::ifstream golden(argv[2], std::ios::binary);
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
    Ref<Js5> sprites = js5(8), fonts = js5(13);

    SoftwareRaster::setSize(pixels, W, H);
    if (hd) initGl();
    Sprites::init(sprites);
    Fonts::load(fonts, sprites);
    Sprites::load(sprites);

    add("fillrect", [] { fillRect(10, 10, 100, 50, 0xff0000); });
    add("fillrect-alpha", [] { fillRectAlpha(50, 30, 200, 100, 0x00ff00, 128); });
    add("fillrect-edges", [] {
        fillRect(-20, -20, 60, 60, 0xffffff);
        fillRect(W - 30, H - 30, 60, 60, 0xffff00);
    });
    add("drawrect", [] { drawRect(5, 5, 300, 200, 0xffffff); });
    add("drawrect-alpha", [] { drawRectAlpha(20, 20, 100, 100, 0x8080ff, 64); });
    add("hline", [] { drawHorizontalLine(0, 100, W, 0xffff00); });
    add("vline", [] { drawVerticalLine(200, 0, H, 0x00ffff); });
    add("line-diagonal", [] { drawLine(0, 0, W - 1, H - 1, 0xff00ff); });
    add("line-antidiagonal", [] { drawLine(W - 1, 0, 0, H - 1, 0xff8040); });
    add("line-steep", [] { drawLine(100, 10, 130, 300, 0xffffff); });
    add("line-shallow", [] { drawLine(10, 200, 500, 230, 0x40ff40); });
    add("line-thick", [] { drawThickLine(10, 300, 480, 200, 0xffffff, 5); });
    add("clip", [] {
        setClip(100, 80, 300, 200);
        fillRect(0, 0, W, H, 0x808080);
        drawLine(0, 0, W - 1, H - 1, 0xff0000);
        resetClip();
    });

    for (int i = 0; i < 3 && i < Sprites::hitmarks.length(); i++) addSprite("hitmark" + std::to_string(i), Sprites::hitmarks[i]);
    addSprite("hitbar0", Sprites::hitbars[0]);
    addSprite("headiconpk0", Sprites::headiconPks[0]);
    addSprite("headiconprayer1", Sprites::headiconPrayers[1]);
    addSprite("headhint0", Sprites::headhints[0]);
    addSprite("mapmarkhint0", Sprites::mapmarkhints[0]);
    addSprite("cross0", Sprites::crosses[0]);
    addSprite("mapdot1", Sprites::mapdots[1]);
    addSprite("mapflag", Sprites::mapflags);
    addSprite("compass", Sprites::compass);
    addSprite("hintmapedge0", Sprites::hintMapEdge[0]);
    for (int i = 0; i < 2 && i < Sprites::scrollbars.length(); i++) addIndexed("scrollbar" + std::to_string(i), Sprites::scrollbars[i]);
    for (int i = 0; i < 2 && i < Sprites::nameIcons.length(); i++) addIndexed("nameicon" + std::to_string(i), Sprites::nameIcons[i]);

    addFont("p11", Fonts::p11Full);
    addFont("p12", Fonts::p12Full);
    addFont("b12", Fonts::b12Full);

    int lineNo = 0, failures = 0;
    for (size_t c = 0; c < draws.size(); c++) {
        if (hd) GlRaster::clear();
        else SoftwareRaster::clear();
        fillRect(0, 0, W, H, BACKGROUND);
        draws[c]();
        if (hd) readPixels();
        uint64_t h = FNV0;
        for (int i = 0; i < pixels.length(); i++) h = fnv(h, pixels[i]);
        std::string line = names[c] + " " + std::to_string((long long)h), want;
        lineNo++;
        if (!std::getline(golden, want)) want = "<end of golden file>";
        if (!want.empty() && want.back() == '\r') want.pop_back();
        if (line != want) {
            failures++;
            std::printf("line %d differs\n  java: %s\n  c++:  %s\n", lineNo, want.c_str(), line.c_str());
        }
        if (!images.empty()) writePpm(images + "/" + (hd ? "hd-" : "") + names[c] + ".ppm");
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
    // Leave as the client does (platform::exit): a JVM runs no static destructors
    std::fflush(stdout);
    jvm::runBeforeQuickExit();
    std::_Exit(code);
}
