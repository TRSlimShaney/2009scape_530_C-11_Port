// rt4/AttachLocRequest.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/AttachLocRequest.h"

#include "rt4/ChangeLocRequest.h"
#include "rt4/Entity.h"
#include "rt4/GroundDecor.h"
#include "rt4/LinkedList.h"
#include "rt4/Loc.h"
#include "rt4/LocType.h"
#include "rt4/LocTypeList.h"
#include "rt4/Node.h"
#include "rt4/Npc.h"
#include "rt4/NpcList.h"
#include "rt4/PathingEntity.h"
#include "rt4/Player.h"
#include "rt4/PlayerList.h"
#include "rt4/SceneGraph.h"
#include "rt4/Scenery.h"
#include "rt4/Wall.h"
#include "rt4/WallDecor.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- AttachLocRequest ------------------------------------------------------

jvm::Ref<LinkedList> AttachLocRequest::queue;

AttachLocRequest::AttachLocRequest() {
}

AttachLocRequest::~AttachLocRequest() {
}

// client!ph.a (B)V
void AttachLocRequest::loop() {
    while (true) {
        jvm::Ref<AttachLocRequest> request = jvm::jcast<AttachLocRequest>(AttachLocRequest::queue->removeHead());
        if (request == nullptr) {
            return;
        }
        jvm::Ref<PathingEntity> entity;
        jint playerId = 0;
        if (request->entityId < 0) {
            playerId = -request->entityId - 1;
            if (playerId == PlayerList::selfId) {
                entity = PlayerList::self;
            } else {
                entity = PlayerList::players[playerId];
            }
        } else {
            playerId = request->entityId - 1;
            entity = NpcList::npcs[playerId];
        }
        if (entity != nullptr) {
            jvm::Ref<LocType> type = LocTypeList::get(request->locId);
            if (Player::plane < 3) {
            }
            jint width = 0;
            jint length = 0;
            if ((request->angle == 1) || (request->angle == 3)) {
                length = type->width;
                width = type->length;
            } else {
                width = type->width;
                length = type->length;
            }
            jint centerX1 = ((width + 1) >> 1) + request->x;
            jint centerX0 = (width >> 1) + request->x;
            jint centerZ0 = (length >> 1) + request->y;
            jint centerZ1 = ((length + 1) >> 1) + request->y;
            jvm::JArray<jvm::JArray<jint> > tileHeights = SceneGraph::tileHeights[Player::plane];
            jint y = (tileHeights[centerX1][centerZ1] + tileHeights[centerX0][centerZ1] + tileHeights[centerX0][centerZ0] + tileHeights[centerX1][centerZ0]) >> 2;
            jvm::Ref<Entity> attachment = nullptr;
            jint layer = Loc::LAYERS[request->shape];
            if (layer == 0) {
                jvm::Ref<Wall> wall = SceneGraph::getWall(Player::plane, request->x, request->y);
                if (wall != nullptr) {
                    attachment = wall->primary;
                }
            } else if (layer == 1) {
                jvm::Ref<WallDecor> wallDecor = SceneGraph::getWallDecor(Player::plane, request->x, request->y);
                if (wallDecor != nullptr) {
                    attachment = wallDecor->primary;
                }
            } else if (layer == 2) {
                jvm::Ref<Scenery> scenery = SceneGraph::getScenery(Player::plane, request->x, request->y);
                if (scenery != nullptr) {
                    attachment = scenery->entity;
                }
            } else if (layer == 3) {
                jvm::Ref<GroundDecor> groundDecor = SceneGraph::getGroundDecor(Player::plane, request->x, request->y);
                if (groundDecor != nullptr) {
                    attachment = groundDecor->entity;
                }
            }
            if (attachment != nullptr) {
                ChangeLocRequest::push(Player::plane, request->y, 0, request->x, request->resetLoops + 1, -1, layer, 0, request->setLoops + 1);
                entity->attachmentResetAt = request->resetLoops + client::loop;
                entity->attachmentYFine = length * 64 + request->y * 128;
                entity->attachmentXFine = width * 64 + request->x * 128;
                entity->attachment = attachment;
                jint x0Delta = request->x0Delta;
                entity->attachmentY = y;
                entity->attachmentSetAt = client::loop + request->setLoops;
                jint x1Delta = request->x1Delta;
                jint y0Delta = request->y0Delta;
                jint y1Delta = request->y1Delta;
                jint temp = 0;
                if (x0Delta > x1Delta) {
                    temp = x0Delta;
                    x0Delta = x1Delta;
                    x1Delta = temp;
                }
                entity->attachmentX1 = request->x + x1Delta;
                if (y0Delta > y1Delta) {
                    temp = y0Delta;
                    y0Delta = y1Delta;
                    y1Delta = temp;
                }
                entity->attachmentY0 = request->y + y0Delta;
                entity->attachmentY1 = y1Delta + request->y;
                entity->atachmentX0 = request->x + x0Delta;
            }
        }
    }
}

// client!nh.a (IIIIIIIIIIIII)V
void AttachLocRequest::push(jint x1Delta, jint setLoops, jint entityId, jint resetLoops, jint y, jint y1Delta, jint angle, jint x0Delta, jint x, jint shape, jint y0Delta, jint locId) {
    jvm::Ref<AttachLocRequest> req = jvm::jnew<AttachLocRequest>();
    req->angle = angle;
    req->resetLoops = resetLoops;
    req->setLoops = setLoops;
    req->y1Delta = y1Delta;
    req->entityId = entityId;
    req->x = x;
    req->y0Delta = y0Delta;
    req->y = y;
    req->locId = locId;
    req->x0Delta = x0Delta;
    req->x1Delta = x1Delta;
    req->shape = shape;
    AttachLocRequest::queue->addTail(req);
}

// static initializers, in Java's textual order
void AttachLocRequest::clinit() {
    queue = jvm::jnew<LinkedList>();
}


} // namespace rt4
