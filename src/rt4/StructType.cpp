// rt4/StructType.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/StructType.h"

#include "rt4/Buffer.h"
#include "rt4/HashTable.h"
#include "rt4/IntNode.h"
#include "rt4/IntUtils.h"
#include "rt4/JagString.h"
#include "rt4/Node.h"
#include "rt4/SecondaryNode.h"
#include "rt4/StringNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- StructType ------------------------------------------------------------

StructType::StructType() {
}

StructType::~StructType() {
}

// client!lk.a (IIB)I
jint StructType::getParam(jint paramId, jint defaultValue) {
    if (this->params == nullptr) {
        return defaultValue;
    } else {
        jvm::Ref<IntNode> node = jvm::jcast<IntNode>(this->params->get((jlong)paramId));
        return node == nullptr ? defaultValue : node->value;
    }
}

// client!lk.a (Lclient!wa;IB)V
void StructType::decode(jvm::Ref<Buffer> buf, jint opcode) {
    if (opcode != 249) {
        return;
    }
    jint count = buf->g1();
    jint i = 0;
    if (this->params == nullptr) {
        i = IntUtils::clp2(count);
        this->params = jvm::jnew<HashTable>(i);
    }
    for (i = 0; i < count; i++) {
        jboolean isString = buf->g1() == 1;
        jint key = buf->g3();
        jvm::Ref<Node> node;
        if (isString) {
            node = jvm::jnew<StringNode>(buf->gjstr());
        } else {
            node = jvm::jnew<IntNode>(buf->g4());
        }
        this->params->put(node, (jlong)key);
    }
}

// client!lk.a (Lclient!na;BI)Lclient!na;
jvm::Ref<JagString> StructType::getParam(jvm::Ref<JagString> defaultValue, jint paramId) {
    if (this->params == nullptr) {
        return defaultValue;
    } else {
        jvm::Ref<StringNode> node = jvm::jcast<StringNode>(this->params->get((jlong)paramId));
        return node == nullptr ? defaultValue : node->value;
    }
}

// client!lk.a (ILclient!wa;)V
void StructType::decode(jvm::Ref<Buffer> buf) {
    while (true) {
        jint opcode = buf->g1();
        if (opcode == 0) {
            return;
        }
        this->decode(buf, opcode);
    }
}


} // namespace rt4
