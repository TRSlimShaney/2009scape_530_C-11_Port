#ifndef RT4_GLBUFFER_H
#define RT4_GLBUFFER_H

#include <cstdint>

#include "core/Array.h"

namespace rt4 {

class Client;
class GlVertexBufferObject;

// What OpenGL reads vertices, or the indices of them, from: a place in a buffer on the graphics card,
// or in bytes of this program's.
class GlBuffer : public Object {
public:
    GlBuffer();
    virtual ~GlBuffer();

    Ref<GlVertexBufferObject> vbo;
    Array<int8_t> bytes;  // used if there is no vbo
    bool valid = false;
    int pointer = 0;  // the offset of the first value
    int stride = 0;

    // Not in the original, on a console: smaller formats of a model, which are told by their strides. The vertices are
    // whole numbers, there are few enough corners for short indices, and without a texture there are no coordinates.
    static const int SHORT_VERTEX = 8, SHORT_TRIANGLE = 6, NO_COORDINATES = 0;

    void set(const Ref<GlVertexBufferObject>& newVbo, const Array<int8_t>& newBytes, int newStride);
    // To the card, or if it has no such buffers these bytes are kept; don't change them afterwards.
    void upload(Client& client, const Array<int8_t>& data, int size);
    void bindArray(Client& client) const;
    void bindElementArray(Client& client) const;
    // For glVertexPointer and the like, once it's bound
    const void* at(int offset) const;
};

} // namespace rt4

#endif
