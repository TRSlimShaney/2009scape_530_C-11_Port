#include "graphics/GlCleaner.h"

#include "client/Client.h"
#include <mutex>
#include <vector>

#include "platform/OpenGL.h"

namespace rt4 {

struct GlCleaner::Waiting {
    std::vector<GLuint> names;
    int size = 0;

    void clear() {
        names.clear();
        size = 0;
    }
};

struct GlCleaner::Hidden {
    std::mutex lock;
    Waiting textures, textures2d, buffers, lists;
};

namespace {

typedef GlCleaner::Hidden Hidden;

} // namespace

GlCleaner::GlCleaner() : hidden(new Hidden()) {}
GlCleaner::~GlCleaner() = default;

void GlCleaner::add(Waiting& waiting, int name, int bytes, int context) {
    std::lock_guard<std::mutex> lock(hidden->lock);
    if (context != contextId) return;
    waiting.names.push_back((GLuint)name);
    waiting.size += bytes;
}

void GlCleaner::deleteTexture(int id, int size, int context) { add(hidden->textures, id, size, context); }
void GlCleaner::deleteTexture2d(int id, int size, int context) { add(hidden->textures2d, id, size, context); }
void GlCleaner::deleteBuffer(int id, int size, int context) { add(hidden->buffers, id, size, context); }
void GlCleaner::deleteList(int id, int context) { add(hidden->lists, id, 0, context); }

void GlCleaner::process() {
    Hidden& my = *hidden;
    std::lock_guard<std::mutex> lock(my.lock);
    onCardGeometry -= my.buffers.size;
    onCard2d -= my.textures2d.size;
    onCardTexture -= my.textures.size;
    if (!my.buffers.names.empty()) glDeleteBuffers((GLsizei)my.buffers.names.size(), my.buffers.names.data());
    for (Waiting* textures : {&my.textures2d, &my.textures})
        if (!textures->names.empty()) glDeleteTextures((GLsizei)textures->names.size(), textures->names.data());
    for (GLuint list : my.lists.names) glDeleteLists(list, 1);
    for (Waiting* waiting : {&my.buffers, &my.textures2d, &my.textures, &my.lists}) waiting->clear();
}

void GlCleaner::clear() {
    Hidden& my = *hidden;
    std::lock_guard<std::mutex> lock(my.lock);
    contextId++;
    for (Waiting* waiting : {&my.buffers, &my.textures2d, &my.textures, &my.lists}) waiting->clear();
    onCardGeometry = 0;
    onCard2d = 0;
    onCardTexture = 0;
}

} // namespace rt4
