#include "rt4/GlCleaner.h"

#include "rt4/GlRenderer.h"
#include "rt4/IntNode.h"
#include "rt4/LinkedList.h"
#include "rt4/MonotonicClock.h"
#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

int GlCleaner::onCardTexture = 0;
jvm::Ref<LinkedList> GlCleaner::pendingBufferDeletes;
int GlCleaner::contextId = 0;
int64_t GlCleaner::lastGcTime = INT64_C(0);
int GlCleaner::onCard2d = 0;
int GlCleaner::onCardGeometry = 0;
jvm::Ref<LinkedList> GlCleaner::pendingTexture2dDeletes;
jvm::Ref<LinkedList> GlCleaner::pendingTextureDeletes;
jvm::Ref<LinkedList> GlCleaner::pendingListDeletes;
jvm::JArray<int> GlCleaner::deleteIdBatch;
jvm::Monitor GlCleaner::classMonitor;

GlCleaner::GlCleaner() {
}

GlCleaner::~GlCleaner() {
}

void GlCleaner::deleteTexture(int id, int size, int context) {
    JSYNCHRONIZED(classMonitor);
    if (context == contextId) {
        jvm::Ref<IntNode> node = jvm::jnew<IntNode>(size);
        node->key = (int64_t)id;
        pendingTextureDeletes->addTail(node);
    }
}

void GlCleaner::deleteList(int id, int context) {
    JSYNCHRONIZED(classMonitor);
    if (context == contextId) {
        jvm::Ref<IntNode> node = jvm::jnew<IntNode>();
        node->key = (int64_t)id;
        pendingListDeletes->addTail(node);
    }
}

void GlCleaner::clear() {
    JSYNCHRONIZED(classMonitor);
    contextId++;
    pendingBufferDeletes->clear();
    pendingTexture2dDeletes->clear();
    pendingTextureDeletes->clear();
    pendingListDeletes->clear();
    onCardGeometry = 0;
    onCard2d = 0;
    onCardTexture = 0;
}

void GlCleaner::deleteBuffer(int id, int size, int context) {
    JSYNCHRONIZED(classMonitor);
    if (context == contextId) {
        jvm::Ref<IntNode> node = jvm::jnew<IntNode>(size);
        node->key = (int64_t)id;
        pendingBufferDeletes->addTail(node);
    }
}

void GlCleaner::process() {
    JSYNCHRONIZED(classMonitor);
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    int count = 0;
    while (true) {
        jvm::Ref<IntNode> node = jvm::jcast<IntNode>(pendingBufferDeletes->removeHead());
        if (node == nullptr) {
            if (count > 0) {
                gl->glDeleteBuffers(count, deleteIdBatch, 0);
                count = 0;
            }
            while (true) {
                node = jvm::jcast<IntNode>(pendingTexture2dDeletes->removeHead());
                if (node == nullptr) {
                    while (true) {
                        node = jvm::jcast<IntNode>(pendingTextureDeletes->removeHead());
                        if (node == nullptr) {
                            if (count > 0) {
                                gl->glDeleteTextures(count, deleteIdBatch, 0);
                            }
                            while (true) {
                                node = jvm::jcast<IntNode>(pendingListDeletes->removeHead());
                                if (node == nullptr) {
                                    if (onCardGeometry + onCard2d + onCardTexture > 100663296 && MonotonicClock::currentTimeMillis() > lastGcTime + INT64_C(60000)) {
                                        (void)0;
                                        lastGcTime = MonotonicClock::currentTimeMillis();
                                    }
                                    return;
                                }
                                int listId = (int)node->key;
                                gl->glDeleteLists(listId, 1);
                            }
                        }
                        deleteIdBatch[count++] = (int)node->key;
                        onCardTexture -= node->value;
                        if (count == 1000) {
                            gl->glDeleteTextures(count, deleteIdBatch, 0);
                            count = 0;
                        }
                    }
                }
                deleteIdBatch[count++] = (int)node->key;
                onCard2d -= node->value;
                if (count == 1000) {
                    gl->glDeleteTextures(count, deleteIdBatch, 0);
                    count = 0;
                }
            }
        }
        deleteIdBatch[count++] = (int)node->key;
        onCardGeometry -= node->value;
        if (count == 1000) {
            gl->glDeleteBuffers(count, deleteIdBatch, 0);
            count = 0;
        }
    }
}

void GlCleaner::deleteTexture2d(int id, int size, int context) {
    JSYNCHRONIZED(classMonitor);
    if (context == contextId) {
        jvm::Ref<IntNode> node = jvm::jnew<IntNode>(size);
        node->key = (int64_t)id;
        pendingTexture2dDeletes->addTail(node);
    }
}

// static initializers, in Java's textual order
void GlCleaner::clinit() {
    pendingBufferDeletes = jvm::jnew<LinkedList>();
    pendingTexture2dDeletes = jvm::jnew<LinkedList>();
    pendingTextureDeletes = jvm::jnew<LinkedList>();
    pendingListDeletes = jvm::jnew<LinkedList>();
    deleteIdBatch = jvm::JArray<int>(1000);
}

} // namespace rt4
