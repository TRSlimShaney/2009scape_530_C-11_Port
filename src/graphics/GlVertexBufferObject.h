#ifndef RT4_GLVERTEXBUFFEROBJECT_H
#define RT4_GLVERTEXBUFFEROBJECT_H

#include <cstdint>

#include "core/Object.h"

namespace rt4 {

class Client;

// A buffer in the graphics card's memory, for vertices or for the indices of them.
class GlVertexBufferObject : public Object {
    Client& client_;

public:
    GlVertexBufferObject(Client& client, bool stream = false);  // stream: rewritten for almost every use
    virtual ~GlVertexBufferObject();

    void set(const void* data, int size);
    void update(const void* data, int size);  // the same, for a buffer that may be in use
    void bindArray() const;
    void bindElementArray() const;
    void bind(unsigned target) const;
    bool isStream() const { return stream_; }

    const int64_t number;  // from 1 on, and unlike OpenGL's own never used again

private:
    int id_;
    int contextId_;
    int size_ = 0;
    bool stream_;
};

} // namespace rt4

#endif
