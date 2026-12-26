#include "platform/OpenGL.h"

#include <SDL.h>
#include <cstdlib>
#include <cstring>

#include "jvm/Exceptions.h"

#define RT4_GL_DEFINE(result, name, parameters)                                         \
    static result RT4_GL_API name##_missing parameters {                                \
        throw jvm::RuntimeException("The graphics driver does not have " #name);        \
    }                                                                                   \
    result(RT4_GL_API* name) parameters = name##_missing;
RT4_GL_FUNCTIONS(RT4_GL_DEFINE)
#undef RT4_GL_DEFINE

namespace platform {

namespace {
bool s_loaded = false;
int s_contexts = 0;
int s_version = 0;
}

void OpenGl::load() {
#define RT4_GL_LOAD(result, name, parameters)                                               \
    if (void* found = SDL_GL_GetProcAddress(#name)) std::memcpy(&name, &found, sizeof name); \
    else name = name##_missing;
    RT4_GL_FUNCTIONS(RT4_GL_LOAD)
#undef RT4_GL_LOAD
    s_loaded = true;
    s_contexts++;
    s_version = 0;
    if (const char* text = reinterpret_cast<const char*>(glGetString(GL_VERSION))) {
        char* end = nullptr;
        const long major = std::strtol(text, &end, 10);
        if (*end == '.') s_version = (int)(major * 10 + std::strtol(end + 1, nullptr, 10));
    }
}

void OpenGl::unload() {
#define RT4_GL_UNLOAD(result, name, parameters) name = name##_missing;
    RT4_GL_FUNCTIONS(RT4_GL_UNLOAD)
#undef RT4_GL_UNLOAD
    s_loaded = false;
}

bool OpenGl::isLoaded() { return s_loaded; }
int OpenGl::contextNumber() { return s_contexts; }
int OpenGl::version() { return s_version; }

std::string OpenGl::describe(GLenum name) {
    const GLubyte* const text = glGetString(name);
    return text ? reinterpret_cast<const char*>(text) : "";
}

bool OpenGl::hasExtension(const char* name) { return SDL_GL_ExtensionSupported(name) == SDL_TRUE; }
void OpenGl::setSwapInterval(int interval) { SDL_GL_SetSwapInterval(interval); }

int OpenGl::newTexture() {
    GLuint name = 0;
    glGenTextures(1, &name);
    return (int)name;
}

int OpenGl::newBuffer() {
    GLuint name = 0;
    glGenBuffers(1, &name);
    return (int)name;
}

void OpenGl::deleteTexture(int name) {
    const GLuint texture = (GLuint)name;
    glDeleteTextures(1, &texture);
}

void OpenGl::deleteBuffer(int name) {
    const GLuint buffer = (GLuint)name;
    glDeleteBuffers(1, &buffer);
}

} // namespace platform
