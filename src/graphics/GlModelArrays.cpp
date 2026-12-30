#include "graphics/GlModelArrays.h"

#include "client/Client.h"
#include "config/ConsoleProfile.h"
#include <cstdint>
#include <iterator>
#include <map>
#include <mutex>
#include <vector>

#include "graphics/GlBuffer.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlVertexBufferObject.h"
#include "platform/OpenGL.h"

namespace rt4 {

namespace {

const int POOL_VERTICES = 1 << 19, POOL_INDICES = 1 << 20;  // 18 and 4 MB
const int LARGEST = 1 << 16;                                // a model with more is left where it is

// The parts of a range that are free: their starts and lengths
class FreeSpace {
public:
    explicit FreeSpace(int size) { parts_[0] = size; }

    // The first place that is large enough, or -1
    int take(int size) {
        for (std::map<int, int>::iterator part = parts_.begin(); part != parts_.end(); ++part) {
            if (part->second < size) continue;
            const int start = part->first, left = part->second - size;
            parts_.erase(part);
            if (left > 0) parts_[start + size] = left;
            return start;
        }
        return -1;
    }

    void give(int start, int size) {
        std::map<int, int>::iterator next = parts_.lower_bound(start);
        if (next != parts_.end() && next->first == start + size) {
            size += next->second;
            next = parts_.erase(next);
        }
        if (next != parts_.begin()) {
            const std::map<int, int>::iterator last = std::prev(next);
            if (last->first + last->second == start) {
                last->second += size;
                return;
            }
        }
        parts_[start] = size;
    }

private:
    std::map<int, int> parts_;
};

enum Part { VERTICES, COLORS, NORMALS, TEXTURE_COORDINATES, INDICES, PARTS };
const int SIZES[PARTS] = {12, 4, 12, 8, 4};

struct Pool {
    GLuint buffers[PARTS];
    FreeSpace vertices{POOL_VERTICES}, indices{POOL_INDICES};
};

struct Place {
    int pool, firstVertex, vertexCount, firstIndex, indexCount;
};

} // namespace

struct GlModelMemory::Hidden {
    std::vector<Pool> pools;
    int context = -1;  // of the pools
    std::mutex lock;
    std::vector<Place> left;  // by models that are gone, on whichever thread
    int leftContext = -1;
    bool isInScope = false;
    int boundPool = -1;  // only told in a Scope
    bool boundNormals;
};

namespace {

typedef GlModelMemory::Hidden Hidden;

void addPool(Client& client, Hidden& my) {
    Pool pool;
    for (int part = 0; part < PARTS; part++) {
        pool.buffers[part] = (GLuint)platform::OpenGl::newBuffer();
        const int size = SIZES[part] * (part == INDICES ? POOL_INDICES : POOL_VERTICES);
        glBindBuffer(GL_COPY_WRITE_BUFFER, pool.buffers[part]);
        glBufferData(GL_COPY_WRITE_BUFFER, size, nullptr, GL_STATIC_DRAW);
        client.glCleaner.onCardGeometry += size;
    }
    my.pools.push_back(pool);
}

void freeLeftPlaces(Hidden& my) {
    std::lock_guard<std::mutex> lock(my.lock);
    if (my.leftContext == my.context) {
        for (const Place& place : my.left) {
            my.pools[place.pool].vertices.give(place.firstVertex, place.vertexCount);
            my.pools[place.pool].indices.give(place.firstIndex, place.indexCount);
        }
    }
    my.left.clear();
}

void copy(const GlBuffer& from, GLuint to, int first, int count, int size) {
    from.vbo->bind(GL_COPY_READ_BUFFER);
    glBindBuffer(GL_COPY_WRITE_BUFFER, to);
    glCopyBufferSubData(GL_COPY_READ_BUFFER, GL_COPY_WRITE_BUFFER, from.pointer, (GLintptr)first * size, (GLsizeiptr)count * size);
}

// Whether it can be copied: on the card, not rewritten, and without other parts in between
bool isStill(const GlBuffer& buffer, Part part) { return buffer.vbo && !buffer.vbo->isStream() && (part == INDICES ? buffer.stride != GlBuffer::SHORT_TRIANGLE : buffer.stride == SIZES[part]); }

void bindPool(Hidden& my, int index, bool withNormals) {
    if (my.isInScope && my.boundPool == index && my.boundNormals == withNormals) return;
    const Pool& pool = my.pools[index];
    glBindBuffer(GL_ARRAY_BUFFER, pool.buffers[VERTICES]);
    glVertexPointer(3, GL_FLOAT, SIZES[VERTICES], nullptr);
    glBindBuffer(GL_ARRAY_BUFFER, pool.buffers[COLORS]);
    glColorPointer(4, GL_UNSIGNED_BYTE, SIZES[COLORS], nullptr);
    if (withNormals) {
        glBindBuffer(GL_ARRAY_BUFFER, pool.buffers[NORMALS]);
        glNormalPointer(GL_FLOAT, SIZES[NORMALS], nullptr);
    }
    glBindBuffer(GL_ARRAY_BUFFER, pool.buffers[TEXTURE_COORDINATES]);
    glTexCoordPointer(2, GL_FLOAT, SIZES[TEXTURE_COORDINATES], nullptr);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, pool.buffers[INDICES]);
    my.boundPool = index;
    my.boundNormals = withNormals;
}

void bindBuffers(Client& client, Hidden& my, const GlModelArrays::Buffers& buffers) {
    my.boundPool = -1;
    // Most often several are in the same buffer.
    const GlBuffer* bound = nullptr;
    const auto bind = [&bound, &client](const GlBuffer& buffer) {
        if (!bound || bound->vbo != buffer.vbo) buffer.bindArray(client);
        bound = &buffer;
    };
    bind(buffers.vertices);
    const GLenum vertexType = buffers.vertices.stride == GlBuffer::SHORT_VERTEX ? GL_SHORT : GL_FLOAT;
    glVertexPointer(3, vertexType, buffers.vertices.stride, buffers.vertices.at(0));
    // OpenGL reads some in any case.
    const bool hasCoordinates = buffers.textureCoordinates.stride != GlBuffer::NO_COORDINATES;
    if (!hasCoordinates) glTexCoordPointer(2, vertexType, buffers.vertices.stride, buffers.vertices.at(0));
    bind(buffers.colors);
    glColorPointer(4, GL_UNSIGNED_BYTE, buffers.colors.stride, buffers.colors.at(0));
    if (buffers.normals) {
        bind(*buffers.normals);
        glNormalPointer(GL_FLOAT, buffers.normals->stride, buffers.normals->at(0));
    }
    if (hasCoordinates) {
        bind(buffers.textureCoordinates);
        glTexCoordPointer(2, GL_FLOAT, buffers.textureCoordinates.stride, buffers.textureCoordinates.at(0));
    }
    buffers.indices.bindElementArray(client);
}

} // namespace

GlModelMemory::GlModelMemory() : hidden(new Hidden()) {}
GlModelMemory::~GlModelMemory() = default;

GlModelArrays::~GlModelArrays() { leavePlace(); }

void GlModelArrays::leavePlace() {
    GlModelMemory::Hidden& my = *client_.glModelMemory.hidden;
    if (pool_ == -1) return;
    std::lock_guard<std::mutex> lock(my.lock);
    if (my.leftContext != context_) {
        // Places are only told apart by context; those of an earlier one went with it.
        if (context_ < my.leftContext) {
            pool_ = -1;
            return;
        }
        my.left.clear();
        my.leftContext = context_;
    }
    my.left.push_back(Place{pool_, firstVertex_, vertexCount_, firstIndex_, indexCount_});
    pool_ = -1;
}

void GlModelArrays::takePlace(const Buffers& buffers) {
    GlModelMemory::Hidden& my = *client_.glModelMemory.hidden;
    if (buffers.vertexCount > LARGEST || buffers.triangleCount * 3 > LARGEST) return;
    if (my.context != client_.glCleaner.contextId) {
        my.pools.clear();
        my.context = client_.glCleaner.contextId;
    }
    freeLeftPlaces(my);
    vertexCount_ = buffers.vertexCount;
    indexCount_ = buffers.triangleCount * 3;
    int index = 0;
    for (;; index++) {
        if (index == (int)my.pools.size()) addPool(client_, my);
        Pool& pool = my.pools[index];
        firstVertex_ = pool.vertices.take(vertexCount_);
        if (firstVertex_ == -1) continue;
        firstIndex_ = pool.indices.take(indexCount_);
        if (firstIndex_ != -1) break;
        pool.vertices.give(firstVertex_, vertexCount_);
    }
    pool_ = index;
    context_ = my.context;
    const GLuint* const to = my.pools[index].buffers;
    copy(buffers.vertices, to[VERTICES], firstVertex_, vertexCount_, SIZES[VERTICES]);
    copy(buffers.colors, to[COLORS], firstVertex_, vertexCount_, SIZES[COLORS]);
    if (buffers.normals) copy(*buffers.normals, to[NORMALS], firstVertex_, vertexCount_, SIZES[NORMALS]);
    copy(buffers.textureCoordinates, to[TEXTURE_COORDINATES], firstVertex_, vertexCount_, SIZES[TEXTURE_COORDINATES]);
    copy(buffers.indices, to[INDICES], firstIndex_, indexCount_, SIZES[INDICES]);
}

void GlModelArrays::use(const Buffers& buffers) {
    GlModelMemory::Hidden& my = *client_.glModelMemory.hidden;
    // A console has no memory for a second copy.
    const bool canMove = !ConsoleProfile::isOn() && platform::OpenGl::version() >= 32 && isStill(buffers.vertices, VERTICES) && isStill(buffers.colors, COLORS) &&
                         (!buffers.normals || isStill(*buffers.normals, NORMALS)) && isStill(buffers.textureCoordinates, TEXTURE_COORDINATES) &&
                         isStill(buffers.indices, INDICES);
    if (canMove) {
        const Key key = {{buffers.vertices.vbo->number, buffers.colors.vbo->number, buffers.normals ? buffers.normals->vbo->number : 0,
                          buffers.textureCoordinates.vbo->number, buffers.indices.vbo->number}};
        if (key != key_ || (pool_ != -1 && context_ != client_.glCleaner.contextId)) {
            leavePlace();
            key_ = key;
        } else if (pool_ == -1) {
            takePlace(buffers);
        }
    } else {
        leavePlace();
        key_ = Key{{}};
    }
    if (pool_ != -1) bindPool(my, pool_, buffers.normals != nullptr);
    else bindBuffers(client_, my, buffers);
}

void GlModelArrays::draw(const Buffers& buffers, int firstTriangle, int triangleCount) const {
    const bool isShort = buffers.indices.stride == GlBuffer::SHORT_TRIANGLE;
    if (pool_ == -1) glDrawElements(GL_TRIANGLES, triangleCount * 3, isShort ? GL_UNSIGNED_SHORT : GL_UNSIGNED_INT, buffers.indices.at(firstTriangle * (isShort ? GlBuffer::SHORT_TRIANGLE : 12)));
    else glDrawElementsBaseVertex(GL_TRIANGLES, triangleCount * 3, GL_UNSIGNED_INT, platform::OpenGl::at((intptr_t)(firstIndex_ + firstTriangle * 3) * 4), firstVertex_);
}

GlModelArrays::Scope::Scope(Client& client) : client_(client) {
    GlModelMemory::Hidden& my = *client_.glModelMemory.hidden;
    my.isInScope = true;
    my.boundPool = -1;
}

GlModelArrays::Scope::~Scope() { GlModelMemory::Hidden& my = *client_.glModelMemory.hidden; my.isInScope = false; }

} // namespace rt4
