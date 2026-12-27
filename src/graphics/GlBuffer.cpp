#include "graphics/GlBuffer.h"

#include "client/Client.h"
#include <cstdint>

#include "graphics/GlRenderer.h"
#include "graphics/GlVertexBufferObject.h"
#include "platform/OpenGL.h"

namespace rt4 {

GlBuffer::GlBuffer() = default;
GlBuffer::~GlBuffer() = default;

void GlBuffer::set(const Ref<GlVertexBufferObject>& newVbo, const Array<int8_t>& newBytes, int newStride) {
    vbo = newVbo;
    bytes = newBytes;
    stride = newStride;
    valid = true;
}

void GlBuffer::upload(Client& client, const Array<int8_t>& data, int size) {
    if (!client.gl.arbVboSupported) {
        set(nullptr, data, stride);
        return;
    }
    const Ref<GlVertexBufferObject> newVbo = makeRef<GlVertexBufferObject>(client);
    newVbo->set(data.data(), size);
    set(newVbo, nullptr, stride);
}

void GlBuffer::bindArray(Client& client) const {
    if (vbo != nullptr) vbo->bindArray();
    else if (client.gl.arbVboSupported) glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void GlBuffer::bindElementArray(Client& client) const {
    if (vbo != nullptr) vbo->bindElementArray();
    else if (client.gl.arbVboSupported) glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

const void* GlBuffer::at(int offset) const {
    return vbo != nullptr ? platform::OpenGl::at(pointer + offset) : bytes.data() + pointer + offset;
}

} // namespace rt4
