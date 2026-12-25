#include "rt4/ServerActiveProperties.h"

#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

ServerActiveProperties::ServerActiveProperties(int events, int targetParam) {
    this->targetParam = targetParam;
    this->events = events;
}

ServerActiveProperties::~ServerActiveProperties() {
}

int ServerActiveProperties::getTargetMask(int events) {
    return (events >> 11) & 0x7F;
}

bool ServerActiveProperties::isButtonEnabled(int button) {
    return ((jvm::ishr(events, (button + 1))) & 0x1) != 0;
}

bool ServerActiveProperties::isObjReplaceEnabled() {
    return ((events >> 29) & 0x1) != 0;
}

int ServerActiveProperties::getDragDepth() {
    return (events >> 18) & 0x7;
}

bool ServerActiveProperties::isResumePauseButtonEnabled() {
    return (events & 0x1) != 0;
}

bool ServerActiveProperties::isObjUseEnabled() {
    return ((events >> 31) & 0x1) != 0;
}

bool ServerActiveProperties::isUseTarget() {
    return ((events >> 22) & 0x1) != 0;
}

bool ServerActiveProperties::isDragTarget() {
    return ((events >> 21) & 0x1) != 0;
}

bool ServerActiveProperties::isObjOpsEnabled() {
    return ((events >> 30) & 0x1) != 0;
}

bool ServerActiveProperties::isObjSwapEnabled() {
    return ((events >> 28) & 0x1) != 0;
}

int ServerActiveProperties::getTargetMask() {
    return getTargetMask(events);
}

} // namespace rt4
