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

StructType::StructType() {
}

StructType::~StructType() {
}

int StructType::getParam(int paramId, int defaultValue) {
    if (params == nullptr) {
        return defaultValue;
    } else {
        Ref<IntNode> node = jcast<IntNode>(params->get((int64_t)paramId));
        return node == nullptr ? defaultValue : node->value;
    }
}

void StructType::decode(Ref<Buffer> buf, int opcode) {
    if (opcode != 249) {
        return;
    }
    int count = buf->g1();
    int i = 0;
    if (params == nullptr) {
        i = IntUtils::clp2(count);
        params = jnew<HashTable>(i);
    }
    for (i = 0; i < count; i++) {
        bool isString = buf->g1() == 1;
        int key = buf->g3();
        Ref<Node> node;
        if (isString) {
            node = jnew<StringNode>(buf->gjstr());
        } else {
            node = jnew<IntNode>(buf->g4());
        }
        params->put(node, (int64_t)key);
    }
}

Ref<JagString> StructType::getParam(Ref<JagString> defaultValue, int paramId) {
    if (params == nullptr) {
        return defaultValue;
    } else {
        Ref<StringNode> node = jcast<StringNode>(params->get((int64_t)paramId));
        return node == nullptr ? defaultValue : node->value;
    }
}

void StructType::decode(Ref<Buffer> buf) {
    while (true) {
        int opcode = buf->g1();
        if (opcode == 0) {
            return;
        }
        decode(buf, opcode);
    }
}

} // namespace rt4
