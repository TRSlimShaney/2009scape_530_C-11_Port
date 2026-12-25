#ifndef RT4_SERVERACTIVEPROPERTIES_H
#define RT4_SERVERACTIVEPROPERTIES_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class ServerActiveProperties : public Node {
public:
    int targetParam{};
    int events{};

    ServerActiveProperties(int events, int targetParam);
    virtual ~ServerActiveProperties();

    static int getTargetMask(int events);
    bool isButtonEnabled(int button);
    bool isObjReplaceEnabled();
    int getDragDepth();
    bool isResumePauseButtonEnabled();
    bool isObjUseEnabled();
    bool isUseTarget();
    bool isDragTarget();
    bool isObjOpsEnabled();
    bool isObjSwapEnabled();
    int getTargetMask();
};

} // namespace rt4

#endif
