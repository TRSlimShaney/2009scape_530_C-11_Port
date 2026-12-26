// See Overlay.h.
#include "platform/Overlay.h"
#include "platform/OpenGL.h"

#include <SDL.h>

#include <atomic>
#include <deque>
#include <mutex>

namespace platform {

constexpr uint32_t Overlay::DIM;

namespace {

std::atomic<bool> g_open(false);
std::mutex g_lock;
std::deque<Overlay::Input> g_inputs;
Overlay::Picture g_picture;
Uint32 g_swallowed = 0;  // (platform thread) mouse buttons pressed on the overlay and not yet released

void push(Overlay::Input::Kind kind, int x, int y) {
    std::lock_guard<std::mutex> l(g_lock);
    // the pointer's last place is all that matters
    if (kind == Overlay::Input::MOVE && !g_inputs.empty() && g_inputs.back().kind == kind) g_inputs.pop_back();
    Overlay::Input input = {kind, x, y};
    g_inputs.push_back(input);
}

void setOpen(bool open) {
    {
        std::lock_guard<std::mutex> l(g_lock);
        g_inputs.clear();
        g_picture = Overlay::Picture();
    }
    g_open = open;
    overlayChanged();
}

void pushText(const char* text) {
    for (const char* c = text; *c; c++)
        if (*c >= 32 && *c < 127) push(Overlay::Input::TEXT, *c, 0);
}

int keyOf(SDL_Keycode code) {
    switch (code) {
        case SDLK_UP: return Overlay::UP;
        case SDLK_DOWN: return Overlay::DOWN;
        case SDLK_LEFT: return Overlay::LEFT;
        case SDLK_RIGHT: return Overlay::RIGHT;
        case SDLK_RETURN: case SDLK_KP_ENTER: return Overlay::ENTER;
        case SDLK_ESCAPE: return Overlay::BACK;
        case SDLK_BACKSPACE: return Overlay::ERASE;
        default: return -1;
    }
}

void quad(float x, float y, float width, float height) {
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex2f(x, y);
    glTexCoord2f(1, 0); glVertex2f(x + width, y);
    glTexCoord2f(1, 1); glVertex2f(x + width, y + height);
    glTexCoord2f(0, 1); glVertex2f(x, y + height);
    glEnd();
}

} // namespace

bool Overlay::isOpen() { return g_open; }

void Overlay::close() {
    if (g_open) setOpen(false);
}

bool Overlay::next(Input& input) {
    std::lock_guard<std::mutex> l(g_lock);
    if (g_inputs.empty()) return false;
    input = g_inputs.front();
    g_inputs.pop_front();
    return true;
}

void Overlay::show(const Picture& picture) {
    {
        std::lock_guard<std::mutex> l(g_lock);
        g_picture = picture;
    }
    overlayChanged();
}

bool Overlay::current(Picture& picture) {
    if (!g_open) return false;
    std::lock_guard<std::mutex> l(g_lock);
    if (g_picture.pixels.empty()) return false;
    picture = g_picture;
    return true;
}

// Releases still go to the game, so that a key or button held as the overlay opens does not stay down.
void Overlay::toggle() { setOpen(!g_open); }

void Overlay::press(Key key) {
    if (g_open) push(Input::KEY, key, 0);
}

bool Overlay::capture(const SDL_Event& e) {
    if ((e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) && e.key.keysym.sym == SDLK_F10) {
        if (e.type == SDL_KEYDOWN && !e.key.repeat) setOpen(!g_open);
        return true;
    }
    if (e.type == SDL_MOUSEBUTTONUP && (g_swallowed & SDL_BUTTON(e.button.button))) {
        g_swallowed &= ~(Uint32)SDL_BUTTON(e.button.button);
        return true;
    }
    if (!g_open) return false;
    switch (e.type) {
        case SDL_KEYDOWN: {
            const int key = keyOf(e.key.keysym.sym);
            if (key != -1) push(Input::KEY, key, 0);
            if (e.key.keysym.sym == SDLK_v && (e.key.keysym.mod & (KMOD_CTRL | KMOD_GUI))) {
                if (char* text = SDL_GetClipboardText()) {
                    pushText(text);
                    SDL_free(text);
                }
            }
            return true;
        }
        case SDL_TEXTINPUT:
            pushText(e.text.text);
            return true;
        case SDL_MOUSEMOTION:
            push(Input::MOVE, e.motion.x, e.motion.y);
            return true;
        case SDL_MOUSEBUTTONDOWN:
            g_swallowed |= SDL_BUTTON(e.button.button);
            if (e.button.button == SDL_BUTTON_LEFT) push(Input::CLICK, e.button.x, e.button.y);
            if (e.button.button == SDL_BUTTON_RIGHT) push(Input::RIGHT_CLICK, e.button.x, e.button.y);
            return true;
        case SDL_MOUSEWHEEL:
            push(Input::WHEEL, 0, e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -e.wheel.y : e.wheel.y);
            return true;
        default:
            return false;
    }
}

void Overlay::drawGl(int windowWidth, int windowHeight) {
    Picture p;
    if (windowWidth <= 0 || windowHeight <= 0 || !current(p)) return;
    GLint program = 0, unpack = 0, matrixMode = 0, units = 1;
    const bool programs = OpenGl::version() >= 20, pixelBuffers = OpenGl::version() >= 21;
    if (programs) {
        glGetIntegerv(GL_CURRENT_PROGRAM, &program);
        glUseProgram(0);
    }
    if (pixelBuffers) {
        glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &unpack);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
    }
    glGetIntegerv(GL_MATRIX_MODE, &matrixMode);
    glPushAttrib(GL_ALL_ATTRIB_BITS);  // with every unit's texture bindings
    glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);
    static const GLenum off[] = {GL_ALPHA_TEST, GL_CULL_FACE, GL_DEPTH_TEST, GL_FOG, GL_LIGHTING, GL_SCISSOR_TEST, GL_STENCIL_TEST,
                                 GL_COLOR_LOGIC_OP, GL_POLYGON_STIPPLE, GL_VERTEX_PROGRAM_ARB, GL_FRAGMENT_PROGRAM_ARB};
    for (GLenum cap : off) glDisable(cap);
    for (int i = 0; i < 6; i++) glDisable(GL_CLIP_PLANE0 + i);
    glGetIntegerv(GL_MAX_TEXTURE_UNITS, &units);
    for (int i = units - 1; i >= 0; i--) {  // ends on unit 0
        glActiveTexture(GL_TEXTURE0 + i);
        static const GLenum texturing[] = {GL_TEXTURE_1D, GL_TEXTURE_2D, GL_TEXTURE_3D, GL_TEXTURE_CUBE_MAP,
                                           GL_TEXTURE_GEN_S, GL_TEXTURE_GEN_T, GL_TEXTURE_GEN_R, GL_TEXTURE_GEN_Q};
        for (GLenum cap : texturing) glDisable(cap);
    }
    glMatrixMode(GL_TEXTURE);
    glPushMatrix();
    glLoadIdentity();
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, windowWidth, windowHeight, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glViewport(0, 0, windowWidth, windowHeight);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glColor4ub(0, 0, 0, (GLubyte)(DIM >> 24));
    quad(0, 0, (float)windowWidth, (float)windowHeight);

    // A texture for this frame only: it is small, and one kept would have to follow the contexts.
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
    glPixelStorei(GL_UNPACK_SWAP_BYTES, GL_FALSE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, p.width, p.height, 0, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, p.pixels.data());
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
    glEnable(GL_TEXTURE_2D);
    quad((float)p.x, (float)p.y, (float)p.width, (float)p.height);
    glDeleteTextures(1, &texture);

    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_TEXTURE);
    glPopMatrix();
    glPopClientAttrib();
    glPopAttrib();
    glMatrixMode((GLenum)matrixMode);
    if (pixelBuffers) glBindBuffer(GL_PIXEL_UNPACK_BUFFER, (GLuint)unpack);
    if (programs) glUseProgram((GLuint)program);
}

} // namespace platform
