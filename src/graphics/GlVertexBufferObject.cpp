#include "graphics/GlVertexBufferObject.h"

#include "client/Client.h"
#include "graphics/GlCleaner.h"
#include "platform/OpenGL.h"
#include "graphics/GlRenderer.h"

namespace rt4 {

namespace {
}

GlVertexBufferObject::GlVertexBufferObject(Client& client, bool stream)
    : client_(client), number(++client_.gl.buffersMade), id_(platform::OpenGl::newBuffer()), contextId_(client_.glCleaner.contextId), stream_(stream) {}

GlVertexBufferObject::~GlVertexBufferObject() { client_.glCleaner.deleteBuffer(id_, size_, contextId_); }

void GlVertexBufferObject::set(const void* data, int size) {
    glBindBuffer(GL_ARRAY_BUFFER, id_);
    glBufferData(GL_ARRAY_BUFFER, size, data, stream_ ? GL_STREAM_DRAW : GL_STATIC_DRAW);
    client_.glCleaner.onCardGeometry += size - size_;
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
