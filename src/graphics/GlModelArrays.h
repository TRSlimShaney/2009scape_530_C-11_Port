#ifndef RT4_GLMODELARRAYS_H
#define RT4_GLMODELARRAYS_H

#include <memory>
#include <array>
#include <cstdint>

namespace rt4 {

class Client;
class GlBuffer;

// Where OpenGL reads the vertices and indices of a model from. Pointing it at another buffer for each of the
// 1500 models of a frame is a large part of what the driver does, and it is the driver the drawing waits for.
// So those that don't change are copied to places in a few large buffers, which stay bound from one model to
// the next.
class GlModelArrays {
    Client& client_;

public:
    struct Buffers {
        const GlBuffer& vertices;
        const GlBuffer& colors;
        const GlBuffer* normals;  // or null
        const GlBuffer& textureCoordinates;
        const GlBuffer& indices;
        int vertexCount, triangleCount;
    };

    explicit GlModelArrays(Client& client) : client_(client) {}
    ~GlModelArrays();
    GlModelArrays(const GlModelArrays&) = delete;
    GlModelArrays& operator=(const GlModelArrays&) = delete;

    // Before drawing. A model gets its place the second time it's drawn from the same buffers: many are only
    // drawn once.
    void use(const Buffers& buffers);
    void draw(const Buffers& buffers, int firstTriangle, int triangleCount) const;

    // While there is one of these nothing else may set OpenGL's pointers. Outside of it they are set for
    // every model, as the rest of the program sets them too.
    class Scope {
        Client& client_;

    public:
        explicit Scope(Client& client);
        ~Scope();
    };

private:
    typedef std::array<int64_t, 5> Key;
    Key key_ = {{}};  // of the buffers of the last time
    int pool_ = -1;   // -1: no place
    int context_ = 0;
    int firstVertex_ = 0, firstIndex_ = 0, vertexCount_ = 0, indexCount_ = 0;

    void takePlace(const Buffers& buffers);
    void leavePlace();
};

// The memory of the graphics card that models lie in
class GlModelMemory {
public:
    GlModelMemory();
    ~GlModelMemory();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;
};

} // namespace rt4

#endif
