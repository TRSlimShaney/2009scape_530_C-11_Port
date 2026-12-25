#ifndef RT4_DELAYEDSTATECHANGE_H
#define RT4_DELAYEDSTATECHANGE_H

#include "jvm/jvm.h"
#include "rt4/SecondaryNode.h"

namespace rt4 {

class HashTable;
class JagString;
class SecondaryLinkedList;

class DelayedStateChange : public SecondaryNode {
public:
    static jvm::Ref<HashTable> changes;
    static jvm::Ref<SecondaryLinkedList> clientQueue;
    static jvm::Ref<SecondaryLinkedList> serverQueue;
    int intArg2{};
    int intArg3{};
    int intArg1{};
    jvm::Ref<JagString> stringArg;

    DelayedStateChange(int type, int id);
    virtual ~DelayedStateChange();

    static void clear();
    static void setComponentModelRotationSpeedServer(int speed, int componentId);
    static void setVarcStrServer(jvm::Ref<JagString> value, int varcId);
    static void setComponentHiddenServer(int componentId, int hidden);
    static void updateVarC(int varcId, int value);
    static void updateComponentModel(int modelType, int modelId, int componentId, int modelArg);
    static void setComponentAnimServer(int componentId, int animId);
    static void updateView(int zoom, int componentId, int rotationY, int rotationX);
    static void setColor(int color, int componentId);
    static void setComponentPositionServer(int x, int componentId, int y);
    static void setComponentTextServer(jvm::Ref<JagString> text, int componentId);
    static void setComponentObjClient(int componentId);
    static void setComponentModelAngleClient(int componentId);
    static void setComponentModelOffsetClient(int componentId);
    static jvm::Ref<DelayedStateChange> create(int type, int id);
    static void setComponentModelClient(int componentId);
    static void setComponentScrollClient(int componentId);
    static jvm::Ref<DelayedStateChange> poll();
    static void setComponentModelOffsetServer(int componentId, int offsetX, int offsetZ, int offsetY);
    static void setComponentTextClient(int componentId);
    static void setComponentAnimClient(int componentId);
    static void setComponentObjServer(int componentId, int count, int objId);
    static void setComponentScrollServer(int scrollHeight, int componentId);
    static void setComponentColorClient(int componentId);
    static void setComponentPositionClient(int componentId);
    static void setVarpClient(int varpId);
    static void setVarcStrClient(int varcId);
    static void setComponentHiddenClient(int componentId);
    void pushClient();
    int64_t getTime();
    int getType();
    int getId();
    void pushServer();

    static void clinit();
};

} // namespace rt4

#endif
