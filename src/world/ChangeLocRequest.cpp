#include "world/ChangeLocRequest.h"

#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "core/LinkedList.h"
#include "core/Node.h"
#include "world/MapLocs.h"
#include "world/SceneGraph.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<LinkedList<ChangeLocRequest>> ChangeLocRequest::queue = makeRef<LinkedList<ChangeLocRequest>>();

void ChangeLocRequest::loop() {
    for (Ref<ChangeLocRequest> request = queue->head(); request != nullptr; request = queue->next()) {
        if (request->resetLoops > 0) {
            request->resetLoops--;
        }
        if (request->resetLoops != 0) {
            if (request->setLoops > 0) {
                request->setLoops--;
            }
            if (request->setLoops == 0 && request->x >= 1 && request->y >= 1 && request->x <= 102 && request->y <= 102 && ((request->newId < 0) || isLocModelReady(request->newId, request->newShape))) {
                MapLocs::replace(request->level, request->layer, request->x, request->y, request->newId, request->newShape, request->newAngle);
                request->setLoops = -1;
                if (request->originalId == request->newId && request->originalId == -1) {
                    request->unlink();
                } else if (request->newId == request->originalId && request->newAngle == request->originalAngle && request->originalShape == request->newShape) {
                    request->unlink();
                }
            }
        } else if ((request->originalId < 0) || isLocModelReady(request->originalId, request->originalShape)) {
            MapLocs::replace(request->level, request->layer, request->x, request->y, request->originalId, request->originalShape, request->originalAngle);
            request->unlink();
        }
    }
}

void ChangeLocRequest::push(int level, int y, int newAngle, int x, int resetLoops, int newId, int layer, int newShape, int setLoops) {
    Ref<ChangeLocRequest> loc = nullptr;
    for (Ref<ChangeLocRequest> l = queue->head(); l != nullptr; l = queue->next()) {
        if (l->level == level && x == l->x && l->y == y && layer == l->layer) {
            loc = l;
            break;
        }
    }
    if (loc == nullptr) {
        loc = makeRef<ChangeLocRequest>();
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

void ChangeLocRequest::init(Ref<ChangeLocRequest> loc) {
    int64_t key = INT64_C(0);
    int originalId = -1;
    int originalShape = 0;
    if (loc->layer == 0) {
        key = SceneGraph::getKey(loc->level, MapLocs::WALL, loc->x, loc->y);
    }
    int originalAngle = 0;
    if (loc->layer == 1) {
        key = SceneGraph::getKey(loc->level, MapLocs::WALL_DECOR, loc->x, loc->y);
    }
    if (loc->layer == 2) {
        key = SceneGraph::getKey(loc->level, MapLocs::SCENERY, loc->x, loc->y);
    }
    if (loc->layer == 3) {
        key = SceneGraph::getKey(loc->level, MapLocs::GROUND_DECOR, loc->x, loc->y);
    }
    if (key != INT64_C(0)) {
        originalId = 2147483647 & (int)ushr64(key, 32);
        originalAngle = ((int)key >> 20) & 0x3;
        originalShape = ((int)key >> 14) & 0x1F;
    }
    loc->originalId = originalId;
    loc->originalShape = originalShape;
    loc->originalAngle = originalAngle;
}

void ChangeLocRequest::flush() {
    for (Ref<ChangeLocRequest> loc = queue->head(); loc != nullptr; loc = queue->next()) {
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
    Ref<LocType> type = LocTypeList::get(locId);
    return type->isReady(shape);
}

} // namespace rt4
