// SMAA over part of a frame (platform/Smaa.cpp): it softens edges inside the rectangle and nothing
// else, rebuilds for a new size, preset and context, and leaves the GL state as it was. Skipped
// (exit 77) without OpenGL 3.3.
#include <SDL.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "platform/Smaa.h"
#include "platform/OpenGL.h"

using platform::Smaa;

namespace {

const int W = 200, H = 150;
int failures = 0;

void check(bool ok, const char* what) {
    if (ok) return;
    failures++;
    std::printf("FAIL: %s\n", what);
}

typedef std::vector<uint32_t> Pixels;

Pixels read() {
    Pixels p((size_t)W * H);
    glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, p.data());
    return p;
}

// A white triangle with slanted edges on black, drawn as the client draws, over the whole frame.
void drawTriangle() {
    glViewport(0, 0, W, H);
    glDisable(GL_SCISSOR_TEST);
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT);
    glColor4f(1, 1, 1, 1);
    glBegin(GL_TRIANGLES);
    glVertex2f(-0.95f, -0.9f);
    glVertex2f(0.9f, -0.55f);
    glVertex2f(-0.2f, 0.93f);
    glEnd();
}

void testRectangle(Smaa::Preset preset, int x, int y, int w, int h) {
    drawTriangle();
    Pixels before = read();
    Smaa::setPreset(preset);
    Smaa::apply(x, y, w, h);
    Pixels after = read();
    int grey = 0, outside = 0, flat = 0;
    for (int py = 0; py < H; py++) {
        for (int px = 0; px < W; px++) {
            size_t i = (size_t)py * W + px;
            if (before[i] == after[i]) continue;
            bool in = px >= x && px < x + w && py >= y && py < y + h;
            if (!in) { outside++; continue; }
            uint32_t v = after[i] & 0xFF;
            if (v > 0 && v < 255) grey++;
            // only a pixel with a different neighbour may change
            bool edge = false;
            for (int dy = -1; dy <= 1; dy++)
                for (int dx = -1; dx <= 1; dx++) {
                    int nx = px + dx, ny = py + dy;
                    if (nx >= 0 && ny >= 0 && nx < W && ny < H && before[(size_t)ny * W + nx] != before[i]) edge = true;
                }
            if (!edge) flat++;
        }
    }
    std::printf("%s %dx%d at %d,%d: %d pixels softened\n", Smaa::name(preset), w, h, x, y, grey);
    if (preset == Smaa::OFF) check(before == after, "off changes nothing");
    else check(grey > 40, "edges are softened");
    check(outside == 0, "nothing outside the rectangle changes");
    check(flat == 0, "nothing away from an edge changes");
}

void testState() {
    static const GLenum values[] = {GL_ACTIVE_TEXTURE, GL_TEXTURE_BINDING_2D, GL_VIEWPORT, GL_SCISSOR_BOX, GL_CURRENT_PROGRAM, GL_BLEND_SRC,
                                    GL_VERTEX_ARRAY_BINDING, GL_DRAW_FRAMEBUFFER_BINDING, GL_READ_FRAMEBUFFER_BINDING, GL_UNPACK_ALIGNMENT,
                                    GL_ALPHA_TEST_FUNC, GL_MATRIX_MODE, GL_DEPTH_WRITEMASK, GL_POLYGON_MODE, GL_ARRAY_BUFFER_BINDING};
    static const GLenum caps[] = {GL_ALPHA_TEST, GL_BLEND, GL_CULL_FACE, GL_DEPTH_TEST, GL_SCISSOR_TEST, GL_FOG, GL_LIGHTING, GL_TEXTURE_2D,
                                  GL_VERTEX_ARRAY};
    const int nv = sizeof values / sizeof *values, nc = sizeof caps / sizeof *caps;
    auto snapshot = [&](std::vector<int>& out) {
        for (int i = 0; i < nv; i++) {
            GLint v[16] = {};
            glGetIntegerv(values[i], v);
            for (int k = 0; k < 4; k++) out.push_back(v[k]);
        }
        for (int unit = 0; unit < 3; unit++) {
            glActiveTexture(GL_TEXTURE0 + unit);
            GLint v[16] = {};
            glGetIntegerv(GL_TEXTURE_BINDING_2D, v);
            out.push_back(v[0]);
            out.push_back(glIsEnabled(GL_TEXTURE_2D));
        }
        glActiveTexture(GL_TEXTURE1);
        for (int i = 0; i < nc; i++) out.push_back(glIsEnabled(caps[i]));
    };
    drawTriangle();
    Pixels plain = read();
    // the kind of state the scene leaves, and some that would stop the passes drawing
    GLuint tex[3];
    glGenTextures(3, tex);
    for (int unit = 0; unit < 3; unit++) {
        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, tex[unit]);
        glEnable(GL_TEXTURE_2D);
    }
    glActiveTexture(GL_TEXTURE1);
    static const GLenum on[] = {GL_ALPHA_TEST, GL_BLEND, GL_CULL_FACE, GL_DEPTH_TEST, GL_SCISSOR_TEST, GL_FOG, GL_LIGHTING};
    for (GLenum cap : on) glEnable(cap);
    glAlphaFunc(GL_GREATER, 0.9f);
    glBlendFunc(GL_ZERO, GL_ONE);
    glCullFace(GL_FRONT_AND_BACK);
    glDepthMask(false);
    glScissor(3, 4, 5, 6);
    glEnableClientState(GL_VERTEX_ARRAY);
    std::vector<int> before, after;
    snapshot(before);
    Smaa::setPreset(Smaa::HIGH);
    Smaa::apply(0, 0, W, H);
    snapshot(after);
    check(before == after, "the GL state is left as it was");
    check(plain != read(), "it draws whatever the state was");
    check(glGetError() == GL_NO_ERROR, "no GL error");
    for (GLenum cap : on) glDisable(cap);
    for (int unit = 2; unit >= 0; unit--) {
        glActiveTexture(GL_TEXTURE0 + unit);
        glDisable(GL_TEXTURE_2D);
    }
    glDepthMask(true);
    glDisableClientState(GL_VERTEX_ARRAY);
}

// Runs in a context of its own; false if it can't.
bool runContext(int samples) {
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, samples ? 1 : 0);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, samples);
    SDL_Window* window = SDL_CreateWindow("test_smaa", 0, 0, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    SDL_GLContext context = window ? SDL_GL_CreateContext(window) : nullptr;
    if (!context) {
        std::printf("no OpenGL context: %s\n", SDL_GetError());
        if (window) SDL_DestroyWindow(window);
        return false;
    }
    platform::OpenGl::load();
    bool usable = platform::OpenGl::version() >= 30;
    if (usable && samples == 0) {
        // a framebuffer of our own: a hidden window's pixels needn't be kept
        GLuint fbo = 0, buffers[2] = {0, 0};
        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glGenRenderbuffers(2, buffers);
        for (int i = 0; i < 2; i++) {
            glBindRenderbuffer(GL_RENDERBUFFER, buffers[i]);
            glRenderbufferStorage(GL_RENDERBUFFER, i ? GL_DEPTH_COMPONENT24 : GL_RGBA8, W, H);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, i ? GL_DEPTH_ATTACHMENT : GL_COLOR_ATTACHMENT0,
                                                                                GL_RENDERBUFFER, buffers[i]);
        }
        testRectangle(Smaa::OFF, 0, 0, W, H);
        testRectangle(Smaa::HIGH, 0, 0, W, H);
        testRectangle(Smaa::HIGH, 31, 17, 120, 95);
        testRectangle(Smaa::LOW, 31, 17, 120, 95);
        testRectangle(Smaa::MEDIUM, 0, 0, W, H);
        testRectangle(Smaa::ULTRA, 0, 0, W, H);
        testState();
    } else if (usable) {
        drawTriangle();
        Smaa::setPreset(Smaa::HIGH);
        Smaa::apply(10, 10, 100, 100);
        check(glGetError() == GL_NO_ERROR, "no GL error in a multisampled window");
    }
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    return usable;
}

} // namespace

int main(int, char**) {
    SDL_SetMainReady();
    Smaa::Preset p = Smaa::LOW;
    check(Smaa::parse("on", p) && p == Smaa::HIGH, "on is high");
    check(Smaa::parse("ultra", p) && p == Smaa::ULTRA, "ultra");
    check(!Smaa::parse("best", p) && p == Smaa::ULTRA, "an unknown name changes nothing");
    check(Smaa::parse("off", p) && p == Smaa::OFF, "off");
    if (SDL_Init(SDL_INIT_VIDEO) != 0 || !runContext(0)) {
        std::printf("SKIP: no OpenGL 3.3\n");
        return failures ? 1 : 77;
    }
    runContext(0);  // a second context builds its own objects
    runContext(4);
    std::printf(failures ? "%d failures\n" : "PASS\n", failures);
    return failures ? 1 : 0;
}
