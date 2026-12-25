#ifndef RT4_ATTACHLOCREQUEST_H
#define RT4_ATTACHLOCREQUEST_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class LinkedList;

class AttachLocRequest : public Node {
public:
    static jvm::Ref<LinkedList> queue;
    int setLoops{};
    int x0Delta{};
    int locId{};
    int x{};
    int x1Delta{};
    int entityId{};
    int y0Delta{};
    int shape{};
    int y1Delta{};
    int y{};
    int resetLoops{};
    int angle{};

    AttachLocRequest();
    virtual ~AttachLocRequest();

    static void loop();
    static void push(int x1Delta, int setLoops, int entityId, int resetLoops, int y, int y1Delta, int angle, int x0Delta, int x, int shape, int y0Delta, int locId);

    static void clinit();
};

} // namespace rt4

#endif
