// The enlarged HUD's filter (platform/SharpTexture.cpp): the texture as it is at its own size, every texel
// whole at another, nothing from beside the part drawn, tint, mask and tiles. Skipped (exit 77) without
// OpenGL 3.
#include <SDL.h>
#include <SDL_opengl.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "platform/SharpTexture.h"

using platform::SharpTexture;

namespace {

const int W = 128, H = 128, N = 16;  // the frame, the texture
int failures = 0;

void check(bool ok, const char* what) {
    if (ok) return;
    failures++;
    std::printf("FAIL: %s\n", what);
}

template <class F>
F entry(const char* name) { return reinterpret_cast<F>(SDL_GL_GetProcAddress(name)); }

typedef std::vector<uint32_t> Pixels;  // R in the low byte
typedef jext::com_jogamp_opengl_GL2 GL;

const uint32_t BACK = 0xFF000000;

GLuint texture(const Pixels& p, int size) {
    GLuint id = 0;
    entry<void(APIENTRY*)(GLsizei, GLuint*)>("glGenTextures")(1, &id);
    entry<void(APIENTRY*)(GLenum, GLuint)>("glBindTexture")(GL_TEXTURE_2D, id);
    entry<void(APIENTRY*)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*)>("glTexImage2D")(
        GL_TEXTURE_2D, 0, GL_RGBA8, size, size, 0, GL_RGBA, GL_UNSIGNED_BYTE, p.data());
    auto parameter = entry<void(APIENTRY*)(GLenum, GLenum, GLint)>("glTexParameteri");
    parameter(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    parameter(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    return id;
}

// Texels u0..u1, v0..v1 at the frame's top left, size pixels square; the picture, top down.
Pixels draw(GL& gl, float u0, float v0, float u1, float v1, int size) {
    gl.glClear(GL_COLOR_BUFFER_BIT);
    const float s0 = u0 / N, t0 = v0 / N, s1 = u1 / N, t1 = v1 / N;
    gl.glBegin(GL_TRIANGLE_FAN);
    gl.glMultiTexCoord2f(GL_TEXTURE1, 1, 0); gl.glTexCoord2f(s1, t0); gl.glVertex2f((float)size, (float)H);
    gl.glMultiTexCoord2f(GL_TEXTURE1, 0, 0); gl.glTexCoord2f(s0, t0); gl.glVertex2f(0, (float)H);
    gl.glMultiTexCoord2f(GL_TEXTURE1, 0, 1); gl.glTexCoord2f(s0, t1); gl.glVertex2f(0, (float)(H - size));
    gl.glMultiTexCoord2f(GL_TEXTURE1, 1, 1); gl.glTexCoord2f(s1, t1); gl.glVertex2f((float)size, (float)(H - size));
    gl.glEnd();
    Pixels p((size_t)W * H), r;
    entry<void(APIENTRY*)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void*)>("glReadPixels")(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, p.data());
    for (int y = 0; y < H; y++) r.insert(r.end(), p.begin() + (H - 1 - y) * W, p.begin() + (H - y) * W);
    for (uint32_t& c : r) c |= BACK;
    return r;
}

uint32_t at(const Pixels& p, int x, int y) { return p[(size_t)y * W + x]; }

bool alike(uint32_t a, uint32_t b) {
    for (int i = 0; i < 24; i += 8)
        if (std::abs((int)(a >> i & 255) - (int)(b >> i & 255)) > 1) return false;
    return true;
}

void test(const rt4::Ref<GL>& gl) {
    Pixels image((size_t)N * N);
    uint32_t seed = 1;
    for (uint32_t& c : image) {
        seed = seed * 1103515245 + 12345;
        c = seed >> 28 < 4 ? 0 : (seed >> 4 & 0xFFFFFF) | BACK;  // some clear, as sprites have it: black
    }
    gl->glViewport(0, 0, W, H);
    gl->glMatrixMode(GL_PROJECTION);
    gl->glLoadIdentity();
    gl->glOrtho(0, W, 0, H, -1, 1);
    gl->glEnable(GL_BLEND);
    gl->glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    gl->glClearColor(0, 0, 0, 1);
    gl->glColor4f(1, 1, 1, 1);
    texture(image, N);
    gl->glEnable(GL_TEXTURE_2D);
    auto shown = [&](int x, int y) { return image[(size_t)y * N + x] | BACK; };

    const Pixels plain = draw(*gl, 0, 0, N, N, N);
    check(SharpTexture::begin(gl, 0, 0, N, N, 0), "begins");
    check(draw(*gl, 0, 0, N, N, N) == plain, "its own size is unchanged");
    bool whole = true;
    for (int size : {24, 28, 40, 48}) {
        const Pixels p = draw(*gl, 0, 0, N, N, size);
        for (int y = 0; y < size; y++)
            for (int x = 0; x < size; x++) {
                // a window pixel that lies in one texel shows it
                const int u = x * N / size, v = y * N / size;
                if (((x + 1) * N - 1) / size == u && ((y + 1) * N - 1) / size == v) whole = whole && alike(at(p, x, y), shown(u, v));
            }
    }
    check(whole, "texels are whole at other sizes");
    SharpTexture::end();

    // a white part in red: none of the red
    Pixels red((size_t)N * N, 0xFF0000FF);
    for (int y = 4; y < 8; y++)
        for (int x = 4; x < 8; x++) red[(size_t)y * N + x] = 0xFFFFFFFF;
    texture(red, N);
    SharpTexture::begin(gl, 4, 4, 4, 4, 0);
    Pixels p = draw(*gl, 4, 4, 8, 8, 7);
    bool white = true;
    for (int y = 0; y < 7; y++)
        for (int x = 0; x < 7; x++) white = white && at(p, x, y) == 0xFFFFFFFF;
    check(white, "nothing from beside the part");

    SharpTexture::begin(gl, 4, 4, 4, 4, SharpTexture::TINT);
    gl->glColor4f(0, 1, 0, 1);
    check(at(draw(*gl, 4, 4, 8, 8, 7), 3, 3) == 0xFF00FF00, "tinted");
    gl->glColor4f(1, 1, 1, 1);

    gl->glActiveTexture(GL_TEXTURE1);
    Pixels half((size_t)4, 0xFFFFFFFF);
    half[0] = half[2] = 0;  // the left
    texture(half, 2);
    gl->glActiveTexture(GL_TEXTURE0);
    SharpTexture::begin(gl, 4, 4, 4, 4, SharpTexture::MASK);
    p = draw(*gl, 4, 4, 8, 8, 40);
    check(at(p, 5, 20) == BACK && at(p, 35, 20) == 0xFFFFFFFF, "masked");

    texture(image, N);
    SharpTexture::begin(gl, 0, 0, N, N, SharpTexture::TILE);
    p = draw(*gl, 0, 0, 2 * N, 2 * N, 6 * N);  // each three times its size
    bool tiled = true;
    for (int y = 0; y < 2 * N; y++)
        for (int x = 0; x < 2 * N; x++) tiled = tiled && alike(at(p, 3 * x + 1, 3 * y + 1), shown(x % N, y % N));
    check(tiled, "tiled");
    SharpTexture::end();
    GLint program = -1;
    entry<void(APIENTRY*)(GLenum, GLint*)>("glGetIntegerv")(GL_CURRENT_PROGRAM, &program);
    check(program == 0, "no program after it");
    check(entry<GLenum(APIENTRY*)()>("glGetError")() == GL_NO_ERROR, "no GL error");
}

bool runContext() {
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_Window* window = SDL_CreateWindow("test_hud", 0, 0, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    SDL_GLContext context = window ? SDL_GL_CreateContext(window) : nullptr;
    if (!context) {
        std::printf("no OpenGL context: %s\n", SDL_GetError());
        if (window) SDL_DestroyWindow(window);
        return false;
    }
    rt4::Ref<GL> gl = rt4::makeRef<GL>();
    gl->load();
    const bool usable = SDL_GL_GetProcAddress("glGenVertexArrays") != nullptr;
    if (usable) {
        // a framebuffer of our own: a hidden window's pixels needn't be kept
        GLuint fbo = 0, buffer = 0;
        entry<PFNGLGENFRAMEBUFFERSPROC>("glGenFramebuffers")(1, &fbo);
        entry<PFNGLBINDFRAMEBUFFERPROC>("glBindFramebuffer")(GL_FRAMEBUFFER, fbo);
        entry<PFNGLGENRENDERBUFFERSPROC>("glGenRenderbuffers")(1, &buffer);
        entry<PFNGLBINDRENDERBUFFERPROC>("glBindRenderbuffer")(GL_RENDERBUFFER, buffer);
        entry<PFNGLRENDERBUFFERSTORAGEPROC>("glRenderbufferStorage")(GL_RENDERBUFFER, GL_RGBA8, W, H);
        entry<PFNGLFRAMEBUFFERRENDERBUFFERPROC>("glFramebufferRenderbuffer")(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, buffer);
        test(gl);
    }
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    return usable;
}

} // namespace

int main(int, char**) {
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO) != 0 || !runContext()) {
        std::printf("SKIP: no OpenGL 3\n");
        return 77;
    }
    runContext();  // a second context builds its own
    std::printf(failures ? "%d failures\n" : "PASS\n", failures);
    return failures ? 1 : 0;
}
