#include "world/AttachLocRequest.h"

#include "client/client.h"
#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "core/LinkedList.h"
#include "core/Node.h"
#include "world/ChangeLocRequest.h"
#include "world/Entity.h"
#include "world/MapLocs.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/PathingEntity.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/SceneGraph.h"
#include "jvm/JavaExternals.h"
#include "world/Tile.h"

namespace rt4 {

Ref<LinkedList<AttachLocRequest>> AttachLocRequest::queue = makeRef<LinkedList<AttachLocRequest>>();

void AttachLocRequest::loop() {
    while (true) {
        Ref<AttachLocRequest> request = queue->removeHead();
        if (request == nullptr) {
            return;
        }
        Ref<PathingEntity> entity;
        int playerId = 0;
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
            Ref<LocType> type = LocTypeList::get(request->locId);
            if (Player::plane < 3) {
            }
            int width = 0;
            int length = 0;
            if ((request->angle == 1) || (request->angle == 3)) {
                length = type->width;
                width = type->length;
            } else {
                width = type->width;
                length = type->length;
            }
            int centerX1 = ((width + 1) >> 1) + request->x;
            int centerX0 = (width >> 1) + request->x;
            int centerZ0 = (length >> 1) + request->y;
            int centerZ1 = ((length + 1) >> 1) + request->y;
            Array<Array<int>> tileHeights = SceneGraph::tileHeights[Player::plane];
            int y = (tileHeights[centerX1][centerZ1] + tileHeights[centerX0][centerZ1] + tileHeights[centerX0][centerZ0] + tileHeights[centerX1][centerZ0]) >> 2;
            const int layer = MapLocs::layerOf(request->shape);
            const Ref<Entity>* const found = SceneGraph::getEntity(Player::plane, layer, request->x, request->y);
            const Ref<Entity> attachment = found == nullptr ? Ref<Entity>() : *found;
            if (attachment != nullptr) {
                ChangeLocRequest::push(Player::plane, request->y, 0, request->x, request->resetLoops + 1, -1, layer, 0, request->setLoops + 1);
                entity->attachment.end = request->resetLoops + client::loop;
                entity->attachment.yFine = length * 64 + request->y * 128;
                entity->attachment.xFine = width * 64 + request->x * 128;
                entity->attachment.entity = attachment;
                int x0Delta = request->x0Delta;
                entity->attachment.height = y;
                entity->attachment.start = client::loop + request->setLoops;
                int x1Delta = request->x1Delta;
                int y0Delta = request->y0Delta;
                int y1Delta = request->y1Delta;
                int temp = 0;
                if (x0Delta > x1Delta) {
                    temp = x0Delta;
                    x0Delta = x1Delta;
                    x1Delta = temp;
                }
                entity->attachment.toX = request->x + x1Delta;
                if (y0Delta > y1Delta) {
                    temp = y0Delta;
                    y0Delta = y1Delta;
                    y1Delta = temp;
                }
                entity->attachment.fromY = request->y + y0Delta;
                entity->attachment.toY = y1Delta + request->y;
                entity->attachment.fromX = request->x + x0Delta;
            }
        }
    }
}

void AttachLocRequest::push(int x1Delta, int setLoops, int entityId, int resetLoops, int y, int y1Delta, int angle, int x0Delta, int x, int shape, int y0Delta, int locId) {
    Ref<AttachLocRequest> req = makeRef<AttachLocRequest>();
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
    queue->addTail(req);
}

} // namespace rt4
