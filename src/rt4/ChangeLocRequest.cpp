// rt4/ChangeLocRequest.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/ChangeLocRequest.h"

#include "rt4/LinkedList.h"
#include "rt4/LocType.h"
#include "rt4/LocTypeList.h"
#include "rt4/Node.h"
#include "rt4/SceneGraph.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ChangeLocRequest ------------------------------------------------------

jvm::Ref<LinkedList> ChangeLocRequest::queue;

ChangeLocRequest::ChangeLocRequest() {
}

ChangeLocRequest::~ChangeLocRequest() {
}

// client!ug.a (B)V
void ChangeLocRequest::loop() {
    for (jvm::Ref<ChangeLocRequest> request = jvm::jcast<ChangeLocRequest>(ChangeLocRequest::queue->head()); request != nullptr; request = jvm::jcast<ChangeLocRequest>(ChangeLocRequest::queue->next())) {
        if (request->resetLoops > 0) {
            request->resetLoops--;
        }
        if (request->resetLoops != 0) {
            if (request->setLoops > 0) {
                request->setLoops--;
            }
            if (request->setLoops == 0 && request->x >= 1 && request->y >= 1 && request->x <= 102 && request->y <= 102 && ((request->newId < 0) || ChangeLocRequest::isLocModelReady(request->newId, request->newShape))) {
                SceneGraph::addLocModel(request->newId, request->x, request->level, request->newAngle, request->y, request->newShape, request->layer);
                request->setLoops = -1;
                if (request->originalId == request->newId && request->originalId == -1) {
                    request->unlink();
                } else if (request->newId == request->originalId && request->newAngle == request->originalAngle && request->originalShape == request->newShape) {
                    request->unlink();
                }
            }
        } else if ((request->originalId < 0) || ChangeLocRequest::isLocModelReady(request->originalId, request->originalShape)) {
            SceneGraph::addLocModel(request->originalId, request->x, request->level, request->originalAngle, request->y, request->originalShape, request->layer);
            request->unlink();
        }
    }
}

// client!ce.a (IIIIIIIIII)V
void ChangeLocRequest::push(jint level, jint y, jint newAngle, jint x, jint resetLoops, jint newId, jint layer, jint newShape, jint setLoops) {
    jvm::Ref<ChangeLocRequest> loc = nullptr;
    for (jvm::Ref<ChangeLocRequest> l = jvm::jcast<ChangeLocRequest>(ChangeLocRequest::queue->head()); l != nullptr; l = jvm::jcast<ChangeLocRequest>(ChangeLocRequest::queue->next())) {
        if (l->level == level && x == l->x && l->y == y && layer == l->layer) {
            loc = l;
            break;
        }
    }
    if (loc == nullptr) {
        loc = jvm::jnew<ChangeLocRequest>();
        loc->x = x;
        loc->y = y;
        loc->level = level;
        loc->layer = layer;
        ChangeLocRequest::init(loc);
        ChangeLocRequest::queue->addTail(loc);
    }
    loc->newShape = newShape;
    loc->setLoops = setLoops;
    loc->resetLoops = resetLoops;
    loc->newId = newId;
    loc->newAngle = newAngle;
}

// client!sf.a (ILclient!cd;)V
void ChangeLocRequest::init(jvm::Ref<ChangeLocRequest> loc) {
    jlong key = INT64_C(0);
    jint originalId = -1;
    jint originalShape = 0;
    if (loc->layer == 0) {
        key = SceneGraph::getWallKey(loc->level, loc->x, loc->y);
    }
    jint originalAngle = 0;
    if (loc->layer == 1) {
        key = SceneGraph::getWallDecorKey(loc->level, loc->x, loc->y);
    }
    if (loc->layer == 2) {
        key = SceneGraph::getSceneryKey(loc->level, loc->x, loc->y);
    }
    if (loc->layer == 3) {
        key = SceneGraph::getGroundDecorKey(loc->level, loc->x, loc->y);
    }
    if (key != INT64_C(0)) {
        originalId = 2147483647 & (jint)(jvm::lushr(key, 32));
        originalAngle = ((jint)key >> 20) & 0x3;
        originalShape = ((jint)key >> 14) & 0x1F;
    }
    loc->originalId = originalId;
    loc->originalShape = originalShape;
    loc->originalAngle = originalAngle;
}

// client!rl.i (I)V
void ChangeLocRequest::flush() {
    for (jvm::Ref<ChangeLocRequest> loc = jvm::jcast<ChangeLocRequest>(ChangeLocRequest::queue->head()); loc != nullptr; loc = jvm::jcast<ChangeLocRequest>(ChangeLocRequest::queue->next())) {
        if (loc->resetLoops == -1) {
            loc->setLoops = 0;
            ChangeLocRequest::init(loc);
        } else {
            loc->unlink();
        }
    }
}

// client!il.a (BII)Z
jboolean ChangeLocRequest::isLocModelReady(jint locId, jint shape) {
    if (shape == 11) {
        shape = 10;
    }
    if (shape >= 5 && shape <= 8) {
        shape = 4;
    }
    jvm::Ref<LocType> type = LocTypeList::get(locId);
    return type->isReady(shape);
}

// static initializers, in Java's textual order
void ChangeLocRequest::clinit() {
    queue = jvm::jnew<LinkedList>();
}


} // namespace rt4
