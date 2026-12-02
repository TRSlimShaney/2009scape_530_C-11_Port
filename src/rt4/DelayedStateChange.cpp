// rt4/DelayedStateChange.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/DelayedStateChange.h"

#include "rt4/HashTable.h"
#include "rt4/JagString.h"
#include "rt4/MonotonicClock.h"
#include "rt4/Node.h"
#include "rt4/SecondaryLinkedList.h"
#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- DelayedStateChange ----------------------------------------------------

jvm::Ref<HashTable> DelayedStateChange::changes;
jvm::Ref<SecondaryLinkedList> DelayedStateChange::clientQueue;
jvm::Ref<SecondaryLinkedList> DelayedStateChange::serverQueue;

// client!da.<init> (II)V
DelayedStateChange::DelayedStateChange(jint type, jint id) {
    this->key = ((jlong)type << 32) | (jlong)id;
}

DelayedStateChange::~DelayedStateChange() {
}

// client!bj.d (B)V
void DelayedStateChange::clear() {
    DelayedStateChange::changes->clear();
    DelayedStateChange::clientQueue->clear();
    DelayedStateChange::serverQueue->clear();
}

// client!pf.a (III)V
void DelayedStateChange::setComponentModelRotationSpeedServer(jint speed, jint componentId) {
    jvm::Ref<DelayedStateChange> change = DelayedStateChange::create(13, componentId);
    change->pushServer();
    change->intArg1 = speed;
}

// client!pi.a (Lclient!na;BI)V
void DelayedStateChange::setVarcStrServer(jvm::Ref<JagString> value, jint varcId) {
    jvm::Ref<DelayedStateChange> change = DelayedStateChange::create(2, varcId);
    change->pushServer();
    change->stringArg = value;
}

// client!mc.c (III)V
void DelayedStateChange::setComponentHiddenServer(jint componentId, jint hidden) {
    jvm::Ref<DelayedStateChange> change = DelayedStateChange::create(7, componentId);
    change->pushServer();
    change->intArg1 = hidden;
}

// client!ke.c (III)V
void DelayedStateChange::updateVarC(jint varcId, jint value) {
    jvm::Ref<DelayedStateChange> change = DelayedStateChange::create(1, varcId);
    change->pushServer();
    change->intArg1 = value;
}

// client!ke.a (IIIBI)V
void DelayedStateChange::updateComponentModel(jint modelType, jint modelId, jint componentId, jint modelArg) {
    jvm::Ref<DelayedStateChange> change = DelayedStateChange::create(4, componentId);
    change->pushServer();
    change->intArg3 = modelArg;
    change->intArg2 = modelType;
    change->intArg1 = modelId;
}

// client!se.a (III)V
void DelayedStateChange::setComponentAnimServer(jint componentId, jint animId) {
    jvm::Ref<DelayedStateChange> change = DelayedStateChange::create(5, componentId);
    change->pushServer();
    change->intArg1 = animId;
}

// client!ve.a (BIIII)V
void DelayedStateChange::updateView(jint zoom, jint componentId, jint rotationY, jint rotationX) {
    jvm::Ref<DelayedStateChange> change = DelayedStateChange::create(8, componentId);
    change->pushServer();
    change->intArg2 = zoom;
    change->intArg1 = rotationX;
    change->intArg3 = rotationY;
}

// client!kk.a (IIB)V
void DelayedStateChange::setColor(jint color, jint componentId) {
    jvm::Ref<DelayedStateChange> change = DelayedStateChange::create(6, componentId);
    change->pushServer();
    change->intArg1 = color;
}

// client!wl.a (IIII)V
void DelayedStateChange::setComponentPositionServer(jint x, jint componentId, jint y) {
    jvm::Ref<DelayedStateChange> change = DelayedStateChange::create(11, componentId);
    change->pushServer();
    change->intArg3 = y;
    change->intArg1 = x;
}

// client!gf.a (Lclient!na;II)V
void DelayedStateChange::setComponentTextServer(jvm::Ref<JagString> text, jint componentId) {
    jvm::Ref<DelayedStateChange> change = DelayedStateChange::create(3, componentId);
    change->pushServer();
    change->stringArg = text;
}

// client!ug.a (IB)V
void DelayedStateChange::setComponentObjClient(jint componentId) {
    jvm::Ref<DelayedStateChange> change = DelayedStateChange::create(9, componentId);
    change->pushClient();
}

// client!mc.a (BI)V
void DelayedStateChange::setComponentModelAngleClient(jint componentId) {
    jvm::Ref<DelayedStateChange> change = DelayedStateChange::create(8, componentId);
    change->pushClient();
}

// client!og.a (II)V
void DelayedStateChange::setComponentModelOffsetClient(jint componentId) {
    jvm::Ref<DelayedStateChange> change = DelayedStateChange::create(10, componentId);
    change->pushClient();
}

// client!te.a (III)Lclient!da;
jvm::Ref<DelayedStateChange> DelayedStateChange::create(jint type, jint id) {
    jvm::Ref<DelayedStateChange> change = jvm::jcast<DelayedStateChange>(DelayedStateChange::changes->get((jlong)id | ((jlong)type << 32)));
    if (change == nullptr) {
        change = jvm::jnew<DelayedStateChange>(type, id);
        DelayedStateChange::changes->put(change, change->key);
    }
    return change;
}

// client!wc.a (ZI)V
void DelayedStateChange::setComponentModelClient(jint componentId) {
    jvm::Ref<DelayedStateChange> change = DelayedStateChange::create(4, componentId);
    change->pushClient();
}

// client!jd.a (IB)V
void DelayedStateChange::setComponentScrollClient(jint componentId) {
    jvm::Ref<DelayedStateChange> change = DelayedStateChange::create(12, componentId);
    change->pushClient();
}

// client!k.a (B)Lclient!da;
jvm::Ref<DelayedStateChange> DelayedStateChange::poll() {
    jvm::Ref<DelayedStateChange> change = jvm::jcast<DelayedStateChange>(DelayedStateChange::serverQueue->head());
    if (change != nullptr) {
        change->unlink();
        change->unlinkSecondary();
        return change;
    }
    do {
        change = jvm::jcast<DelayedStateChange>(DelayedStateChange::clientQueue->head());
        if (change == nullptr) {
            return nullptr;
        }
        if ([&]() -> jboolean { jlong seq1 = change->getTime(); return seq1 > MonotonicClock::currentTimeMillis(); }()) {
            return nullptr;
        }
        change->unlink();
        change->unlinkSecondary();
    } while ((JLONG_MIN & change->secondaryKey) == INT64_C(0));
    return change;
}

// client!lf.a (IIIIB)V
void DelayedStateChange::setComponentModelOffsetServer(jint componentId, jint offsetX, jint offsetZ, jint offsetY) {
    jvm::Ref<DelayedStateChange> change = DelayedStateChange::create(10, componentId);
    change->pushServer();
    change->intArg3 = offsetZ;
    change->intArg1 = offsetY;
    change->intArg2 = offsetX;
}

// client!n.a (II)V
void DelayedStateChange::setComponentTextClient(jint componentId) {
    jvm::Ref<DelayedStateChange> change = DelayedStateChange::create(3, componentId);
    change->pushClient();
}

// client!oi.b (II)V
void DelayedStateChange::setComponentAnimClient(jint componentId) {
    jvm::Ref<DelayedStateChange> change = DelayedStateChange::create(5, componentId);
    change->pushClient();
}

// client!ra.a (BIII)V
void DelayedStateChange::setComponentObjServer(jint componentId, jint count, jint objId) {
    jvm::Ref<DelayedStateChange> change = DelayedStateChange::create(9, componentId);
    change->pushServer();
    change->intArg1 = objId;
    change->intArg3 = count;
}

// client!si.b (IIB)V
void DelayedStateChange::setComponentScrollServer(jint scrollHeight, jint componentId) {
    jvm::Ref<DelayedStateChange> change = DelayedStateChange::create(12, componentId);
    change->pushServer();
    change->intArg1 = scrollHeight;
}

// client!tm.a (II)V
void DelayedStateChange::setComponentColorClient(jint componentId) {
    jvm::Ref<DelayedStateChange> change = DelayedStateChange::create(6, componentId);
    change->pushClient();
}

// client!wl.a (II)V
void DelayedStateChange::setComponentPositionClient(jint componentId) {
    jvm::Ref<DelayedStateChange> change = DelayedStateChange::create(11, componentId);
    change->pushClient();
}

// client!ac.a (BI)V
void DelayedStateChange::setVarpClient(jint varpId) {
    jvm::Ref<DelayedStateChange> change = DelayedStateChange::create(1, varpId);
    change->pushClient();
}

// client!ha.b (II)V
void DelayedStateChange::setVarcStrClient(jint varcId) {
    jvm::Ref<DelayedStateChange> change = DelayedStateChange::create(2, varcId);
    change->pushClient();
}

// client!he.c (II)V
void DelayedStateChange::setComponentHiddenClient(jint componentId) {
    jvm::Ref<DelayedStateChange> change = DelayedStateChange::create(7, componentId);
    change->pushClient();
}

// client!da.a (Z)V
void DelayedStateChange::pushClient() {
    this->secondaryKey = (MonotonicClock::currentTimeMillis() + INT64_C(500)) | (JLONG_MIN & this->secondaryKey);
    DelayedStateChange::clientQueue->addTail(jvm::Ref<SecondaryNode>(this));
}

// client!da.b (Z)J
jlong DelayedStateChange::getTime() {
    return this->secondaryKey & INT64_C(9223372036854775807);
}

// client!da.e (I)I
jint DelayedStateChange::getType() {
    return (jint)((jvm::lushr(this->key, 32)) & INT64_C(255));
}

// client!da.f (B)I
jint DelayedStateChange::getId() {
    return (jint)this->key;
}

// client!da.g (B)V
void DelayedStateChange::pushServer() {
    this->secondaryKey |= JLONG_MIN;
    if (this->getTime() == INT64_C(0)) {
        DelayedStateChange::serverQueue->addTail(jvm::Ref<SecondaryNode>(this));
    }
}

// static initializers, in Java's textual order
void DelayedStateChange::clinit() {
    changes = jvm::jnew<HashTable>(16);
    clientQueue = jvm::jnew<SecondaryLinkedList>();
    serverQueue = jvm::jnew<SecondaryLinkedList>();
}


} // namespace rt4
