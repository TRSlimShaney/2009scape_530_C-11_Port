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

jvm::Ref<LinkedList> ChangeLocRequest::queue;

ChangeLocRequest::ChangeLocRequest() {
}

ChangeLocRequest::~ChangeLocRequest() {
}

void ChangeLocRequest::loop() {
    for (jvm::Ref<ChangeLocRequest> request = jvm::jcast<ChangeLocRequest>(queue->head()); request != nullptr; request = jvm::jcast<ChangeLocRequest>(queue->next())) {
        if (request->resetLoops > 0) {
            request->resetLoops--;
        }
        if (request->resetLoops != 0) {
            if (request->setLoops > 0) {
                request->setLoops--;
            }
            if (request->setLoops == 0 && request->x >= 1 && request->y >= 1 && request->x <= 102 && request->y <= 102 && ((request->newId < 0) || isLocModelReady(request->newId, request->newShape))) {
                SceneGraph::addLocModel(request->newId, request->x, request->level, request->newAngle, request->y, request->newShape, request->layer);
                request->setLoops = -1;
                if (request->originalId == request->newId && request->originalId == -1) {
                    request->unlink();
                } else if (request->newId == request->originalId && request->newAngle == request->originalAngle && request->originalShape == request->newShape) {
                    request->unlink();
                }
            }
        } else if ((request->originalId < 0) || isLocModelReady(request->originalId, request->originalShape)) {
            SceneGraph::addLocModel(request->originalId, request->x, request->level, request->originalAngle, request->y, request->originalShape, request->layer);
            request->unlink();
        }
    }
}

void ChangeLocRequest::push(int level, int y, int newAngle, int x, int resetLoops, int newId, int layer, int newShape, int setLoops) {
    jvm::Ref<ChangeLocRequest> loc = nullptr;
    for (jvm::Ref<ChangeLocRequest> l = jvm::jcast<ChangeLocRequest>(queue->head()); l != nullptr; l = jvm::jcast<ChangeLocRequest>(queue->next())) {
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
        queue->addTail(loc);
    }
    loc->newShape = newShape;
    loc->setLoops = setLoops;
    loc->resetLoops = resetLoops;
    loc->newId = newId;
    loc->newAngle = newAngle;
}

void ChangeLocRequest::init(jvm::Ref<ChangeLocRequest> loc) {
    int64_t key = INT64_C(0);
    int originalId = -1;
    int originalShape = 0;
    if (loc->layer == 0) {
        key = SceneGraph::getWallKey(loc->level, loc->x, loc->y);
    }
    int originalAngle = 0;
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
        originalId = 2147483647 & (int)(jvm::lushr(key, 32));
        originalAngle = ((int)key >> 20) & 0x3;
        originalShape = ((int)key >> 14) & 0x1F;
    }
    loc->originalId = originalId;
    loc->originalShape = originalShape;
    loc->originalAngle = originalAngle;
}

void ChangeLocRequest::flush() {
    for (jvm::Ref<ChangeLocRequest> loc = jvm::jcast<ChangeLocRequest>(queue->head()); loc != nullptr; loc = jvm::jcast<ChangeLocRequest>(queue->next())) {
        if (loc->resetLoops == -1) {
            loc->setLoops = 0;
            ChangeLocRequest::init(loc);
        } else {
            loc->unlink();
        }
    }
}

bool ChangeLocRequest::isLocModelReady(int locId, int shape) {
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
