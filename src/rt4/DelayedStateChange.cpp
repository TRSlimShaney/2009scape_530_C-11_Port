#include "rt4/DelayedStateChange.h"

#include "rt4/HashTable.h"
#include "rt4/JagString.h"
#include "rt4/MonotonicClock.h"
#include "rt4/Node.h"
#include "rt4/SecondaryLinkedList.h"
#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

Ref<HashTable> DelayedStateChange::changes;
Ref<SecondaryLinkedList> DelayedStateChange::clientQueue;
Ref<SecondaryLinkedList> DelayedStateChange::serverQueue;

DelayedStateChange::DelayedStateChange(int type, int id) {
    key = ((int64_t)type << 32) | (int64_t)id;
}

DelayedStateChange::~DelayedStateChange() {
}

void DelayedStateChange::clear() {
    changes->clear();
    clientQueue->clear();
    serverQueue->clear();
}

void DelayedStateChange::setComponentModelRotationSpeedServer(int speed, int componentId) {
    Ref<DelayedStateChange> change = DelayedStateChange::create(13, componentId);
    change->pushServer();
    change->intArg1 = speed;
}

void DelayedStateChange::setVarcStrServer(Ref<JagString> value, int varcId) {
    Ref<DelayedStateChange> change = DelayedStateChange::create(2, varcId);
    change->pushServer();
    change->stringArg = value;
}

void DelayedStateChange::setComponentHiddenServer(int componentId, int hidden) {
    Ref<DelayedStateChange> change = DelayedStateChange::create(7, componentId);
    change->pushServer();
    change->intArg1 = hidden;
}

void DelayedStateChange::updateVarC(int varcId, int value) {
    Ref<DelayedStateChange> change = DelayedStateChange::create(1, varcId);
    change->pushServer();
    change->intArg1 = value;
}

void DelayedStateChange::updateComponentModel(int modelType, int modelId, int componentId, int modelArg) {
    Ref<DelayedStateChange> change = DelayedStateChange::create(4, componentId);
    change->pushServer();
    change->intArg3 = modelArg;
    change->intArg2 = modelType;
    change->intArg1 = modelId;
}

void DelayedStateChange::setComponentAnimServer(int componentId, int animId) {
    Ref<DelayedStateChange> change = DelayedStateChange::create(5, componentId);
    change->pushServer();
    change->intArg1 = animId;
}

void DelayedStateChange::updateView(int zoom, int componentId, int rotationY, int rotationX) {
    Ref<DelayedStateChange> change = DelayedStateChange::create(8, componentId);
    change->pushServer();
    change->intArg2 = zoom;
    change->intArg1 = rotationX;
    change->intArg3 = rotationY;
}

void DelayedStateChange::setColor(int color, int componentId) {
    Ref<DelayedStateChange> change = DelayedStateChange::create(6, componentId);
    change->pushServer();
    change->intArg1 = color;
}

void DelayedStateChange::setComponentPositionServer(int x, int componentId, int y) {
    Ref<DelayedStateChange> change = DelayedStateChange::create(11, componentId);
    change->pushServer();
    change->intArg3 = y;
    change->intArg1 = x;
}

void DelayedStateChange::setComponentTextServer(Ref<JagString> text, int componentId) {
    Ref<DelayedStateChange> change = DelayedStateChange::create(3, componentId);
    change->pushServer();
    change->stringArg = text;
}

void DelayedStateChange::setComponentObjClient(int componentId) {
    Ref<DelayedStateChange> change = DelayedStateChange::create(9, componentId);
    change->pushClient();
}

void DelayedStateChange::setComponentModelAngleClient(int componentId) {
    Ref<DelayedStateChange> change = DelayedStateChange::create(8, componentId);
    change->pushClient();
}

void DelayedStateChange::setComponentModelOffsetClient(int componentId) {
    Ref<DelayedStateChange> change = DelayedStateChange::create(10, componentId);
    change->pushClient();
}

Ref<DelayedStateChange> DelayedStateChange::create(int type, int id) {
    Ref<DelayedStateChange> change = jcast<DelayedStateChange>(changes->get((int64_t)id | ((int64_t)type << 32)));
    if (change == nullptr) {
        change = jnew<DelayedStateChange>(type, id);
        changes->put(change, change->key);
    }
    return change;
}

void DelayedStateChange::setComponentModelClient(int componentId) {
    Ref<DelayedStateChange> change = DelayedStateChange::create(4, componentId);
    change->pushClient();
}

void DelayedStateChange::setComponentScrollClient(int componentId) {
    Ref<DelayedStateChange> change = DelayedStateChange::create(12, componentId);
    change->pushClient();
}

Ref<DelayedStateChange> DelayedStateChange::poll() {
    Ref<DelayedStateChange> change = jcast<DelayedStateChange>(serverQueue->head());
    if (change != nullptr) {
        change->unlink();
        change->unlinkSecondary();
        return change;
    }
    do {
        change = jcast<DelayedStateChange>(clientQueue->head());
        if (change == nullptr) {
            return nullptr;
        }
        if ([&]() -> bool { int64_t seq1 = change->getTime(); return seq1 > MonotonicClock::currentTimeMillis(); }()) {
            return nullptr;
        }
        change->unlink();
        change->unlinkSecondary();
    } while ((INT64_MIN & change->secondaryKey) == INT64_C(0));
    return change;
}

void DelayedStateChange::setComponentModelOffsetServer(int componentId, int offsetX, int offsetZ, int offsetY) {
    Ref<DelayedStateChange> change = DelayedStateChange::create(10, componentId);
    change->pushServer();
    change->intArg3 = offsetZ;
    change->intArg1 = offsetY;
    change->intArg2 = offsetX;
}

void DelayedStateChange::setComponentTextClient(int componentId) {
    Ref<DelayedStateChange> change = DelayedStateChange::create(3, componentId);
    change->pushClient();
}

void DelayedStateChange::setComponentAnimClient(int componentId) {
    Ref<DelayedStateChange> change = DelayedStateChange::create(5, componentId);
    change->pushClient();
}

void DelayedStateChange::setComponentObjServer(int componentId, int count, int objId) {
    Ref<DelayedStateChange> change = DelayedStateChange::create(9, componentId);
    change->pushServer();
    change->intArg1 = objId;
    change->intArg3 = count;
}

void DelayedStateChange::setComponentScrollServer(int scrollHeight, int componentId) {
    Ref<DelayedStateChange> change = DelayedStateChange::create(12, componentId);
    change->pushServer();
    change->intArg1 = scrollHeight;
}

void DelayedStateChange::setComponentColorClient(int componentId) {
    Ref<DelayedStateChange> change = DelayedStateChange::create(6, componentId);
    change->pushClient();
}

void DelayedStateChange::setComponentPositionClient(int componentId) {
    Ref<DelayedStateChange> change = DelayedStateChange::create(11, componentId);
    change->pushClient();
}

void DelayedStateChange::setVarpClient(int varpId) {
    Ref<DelayedStateChange> change = DelayedStateChange::create(1, varpId);
    change->pushClient();
}

void DelayedStateChange::setVarcStrClient(int varcId) {
    Ref<DelayedStateChange> change = DelayedStateChange::create(2, varcId);
    change->pushClient();
}

void DelayedStateChange::setComponentHiddenClient(int componentId) {
    Ref<DelayedStateChange> change = DelayedStateChange::create(7, componentId);
    change->pushClient();
}

void DelayedStateChange::pushClient() {
    secondaryKey = (MonotonicClock::currentTimeMillis() + INT64_C(500)) | (INT64_MIN & secondaryKey);
    clientQueue->addTail(Ref<SecondaryNode>(this));
}

int64_t DelayedStateChange::getTime() {
    return secondaryKey & INT64_C(9223372036854775807);
}

int DelayedStateChange::getType() {
    return (int)((jvm::lushr(key, 32)) & INT64_C(255));
}

int DelayedStateChange::getId() {
    return (int)key;
}

void DelayedStateChange::pushServer() {
    secondaryKey |= INT64_MIN;
    if (getTime() == INT64_C(0)) {
        serverQueue->addTail(Ref<SecondaryNode>(this));
    }
}

// static initializers, in Java's textual order
void DelayedStateChange::clinit() {
    changes = jnew<HashTable>(16);
    clientQueue = jnew<SecondaryLinkedList>();
    serverQueue = jnew<SecondaryLinkedList>();
}

} // namespace rt4
