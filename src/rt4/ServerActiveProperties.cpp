// rt4/ServerActiveProperties.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/ServerActiveProperties.h"

#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ServerActiveProperties ------------------------------------------------

// client!bf.<init> (II)V
ServerActiveProperties::ServerActiveProperties(jint events, jint targetParam) {
    this->targetParam = targetParam;
    this->events = events;
}

ServerActiveProperties::~ServerActiveProperties() {
}

// client!qc.a (BI)I
jint ServerActiveProperties::getTargetMask(jint events) {
    return (events >> 11) & 0x7F;
}

// client!bf.a (IB)Z
jboolean ServerActiveProperties::isButtonEnabled(jint button) {
    return ((jvm::ishr(this->events, (button + 1))) & 0x1) != 0;
}

// client!bf.d (I)Z
jboolean ServerActiveProperties::isObjReplaceEnabled() {
    return ((this->events >> 29) & 0x1) != 0;
}

// client!bf.e (B)I
jint ServerActiveProperties::getDragDepth() {
    return (this->events >> 18) & 0x7;
}

// client!bf.e (I)Z
jboolean ServerActiveProperties::isResumePauseButtonEnabled() {
    return (this->events & 0x1) != 0;
}

// client!bf.f (I)Z
jboolean ServerActiveProperties::isObjUseEnabled() {
    return ((this->events >> 31) & 0x1) != 0;
}

// client!bf.g (I)Z
jboolean ServerActiveProperties::isUseTarget() {
    return ((this->events >> 22) & 0x1) != 0;
}

// client!bf.a (Z)Z
jboolean ServerActiveProperties::isDragTarget() {
    return ((this->events >> 21) & 0x1) != 0;
}

// client!bf.h (I)Z
jboolean ServerActiveProperties::isObjOpsEnabled() {
    return ((this->events >> 30) & 0x1) != 0;
}

// client!bf.f (B)Z
jboolean ServerActiveProperties::isObjSwapEnabled() {
    return ((this->events >> 28) & 0x1) != 0;
}

// client!bf.i (I)I
jint ServerActiveProperties::getTargetMask() {
    return ServerActiveProperties::getTargetMask(this->events);
}


} // namespace rt4
