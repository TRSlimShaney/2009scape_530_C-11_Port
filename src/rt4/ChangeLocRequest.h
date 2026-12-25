#ifndef RT4_CHANGELOCREQUEST_H
#define RT4_CHANGELOCREQUEST_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class LinkedList;

class ChangeLocRequest : public Node {
public:
    static jvm::Ref<LinkedList> queue;
    int y{};
    int level{};
    int originalShape{};
    int originalId{};
    int newAngle{};
    int originalAngle{};
    int newShape{};
    int layer{};
    int x{};
    int newId{};
    int resetLoops = -1;
    int setLoops = 0;

    ChangeLocRequest();
    virtual ~ChangeLocRequest();

    static void loop();
    static void push(int level, int y, int newAngle, int x, int resetLoops, int newId, int layer, int newShape, int setLoops);
    static void init(jvm::Ref<ChangeLocRequest> loc);
    static void flush();
    static bool isLocModelReady(int locId, int shape);

    static void clinit();
};

} // namespace rt4

#endif
