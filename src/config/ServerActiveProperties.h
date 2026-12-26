// What the server lets the user do with a component of an interface.
#ifndef RT4_SERVERACTIVEPROPERTIES_H
#define RT4_SERVERACTIVEPROPERTIES_H

#include "core/Node.h"

namespace rt4 {

class ServerActiveProperties : public Node {
public:
    const int events;       // a bit or a few for each of the below
    const int targetParam;  // a parameter that what it's used on needs to have, or -1

    ServerActiveProperties(int events, int targetParam) : events(events), targetParam(targetParam) {}

    bool isResumePauseButtonEnabled() const { return has(0); }
    bool isButtonEnabled(int button) const { return has((button + 1) & 31); }
    int getTargetMask() const { return events >> 11 & 0x7F; }  // of what it can be used on: see Selection
    int getDragDepth() const { return events >> 18 & 7; }      // how far up the component is that it can be dragged in
    bool isDragTarget() const { return has(21); }
    bool isUseTarget() const { return has(22); }
    // For the items in it
    bool isObjSwapEnabled() const { return has(28); }
    bool isObjReplaceEnabled() const { return has(29); }
    bool isObjOpsEnabled() const { return has(30); }
    bool isObjUseEnabled() const { return has(31); }

private:
    bool has(int bit) const { return (events >> bit & 1) != 0; }
};

} // namespace rt4

#endif
