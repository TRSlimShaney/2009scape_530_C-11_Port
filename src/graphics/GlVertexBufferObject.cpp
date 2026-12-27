#include "graphics/GlVertexBufferObject.h"

#include "client/Client.h"
#include "graphics/GlCleaner.h"
#include "platform/OpenGL.h"

namespace rt4 {

namespace {
int64_t s_made = 0;  // all by the thread that draws
}

GlVertexBufferObject::GlVertexBufferObject(bool stream)
    : number(++s_made), id_(platform::OpenGl::newBuffer()), contextId_(theClient().glCleaner.contextId), stream_(stream) {}

GlVertexBufferObject::~GlVertexBufferObject() { theClient().glCleaner.deleteBuffer(id_, size_, contextId_); }

void GlVertexBufferObject::set(const void* data, int size) {
    glBindBuffer(GL_ARRAY_BUFFER, id_);
    glBufferData(GL_ARRAY_BUFFER, size, data, stream_ ? GL_STREAM_DRAW : GL_STATIC_DRAW);
    theClient().glCleaner.onCardGeometry += size - size_;
    size_ = size;
}

void GlVertexBufferObject::update(const void* data, int size) {
    if (size > size_) {
        set(data, size);
        return;
    }
    glBindBuffer(GL_ARRAY_BUFFER, id_);
    // A new store of the same size first: without it, NVIDIA's driver sometimes let the rewrite reach a
    // draw still in flight, and faces of a model came out in the wrong colour.
    glBufferData(GL_ARRAY_BUFFER, size_, nullptr, stream_ ? GL_STREAM_DRAW : GL_STATIC_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, size, data);
}

void GlVertexBufferObject::bindArray() const { glBindBuffer(GL_ARRAY_BUFFER, id_); }

void GlVertexBufferObject::bindElementArray() const { glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, id_); }

void GlVertexBufferObject::bind(unsigned target) const { glBindBuffer(target, id_); }

} // namespace rt4
