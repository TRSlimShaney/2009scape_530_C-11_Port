#include "graphics/GlCleaner.h"

#include <mutex>
#include <vector>

#include "platform/OpenGL.h"

namespace rt4 {

int GlCleaner::contextId = 0;
int GlCleaner::onCardTexture = 0;
int GlCleaner::onCard2d = 0;
int GlCleaner::onCardGeometry = 0;

namespace {

std::mutex s_lock;

struct Waiting {
    std::vector<GLuint> names;
    int size = 0;

    void add(int name, int bytes, int context) {
        std::lock_guard<std::mutex> lock(s_lock);
        if (context != GlCleaner::contextId) return;
        names.push_back((GLuint)name);
        size += bytes;
    }
    void clear() {
        names.clear();
        size = 0;
    }
};
Waiting s_textures, s_textures2d, s_buffers, s_lists;

} // namespace

void GlCleaner::deleteTexture(int id, int size, int context) { s_textures.add(id, size, context); }
void GlCleaner::deleteTexture2d(int id, int size, int context) { s_textures2d.add(id, size, context); }
void GlCleaner::deleteBuffer(int id, int size, int context) { s_buffers.add(id, size, context); }
void GlCleaner::deleteList(int id, int context) { s_lists.add(id, 0, context); }

void GlCleaner::process() {
    std::lock_guard<std::mutex> lock(s_lock);
    onCardGeometry -= s_buffers.size;
    onCard2d -= s_textures2d.size;
    onCardTexture -= s_textures.size;
    if (!s_buffers.names.empty()) glDeleteBuffers((GLsizei)s_buffers.names.size(), s_buffers.names.data());
    for (Waiting* textures : {&s_textures2d, &s_textures})
        if (!textures->names.empty()) glDeleteTextures((GLsizei)textures->names.size(), textures->names.data());
    for (GLuint list : s_lists.names) glDeleteLists(list, 1);
    for (Waiting* waiting : {&s_buffers, &s_textures2d, &s_textures, &s_lists}) waiting->clear();
}

void GlCleaner::clear() {
    std::lock_guard<std::mutex> lock(s_lock);
    contextId++;
    for (Waiting* waiting : {&s_buffers, &s_textures2d, &s_textures, &s_lists}) waiting->clear();
    onCardGeometry = 0;
    onCard2d = 0;
    onCardTexture = 0;
}

} // namespace rt4
