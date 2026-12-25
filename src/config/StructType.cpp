#include "config/StructType.h"

#include "core/Buffer.h"
#include "core/HashTable.h"
#include "core/IntNode.h"
#include "core/IntUtils.h"
#include "core/JagString.h"
#include "core/Node.h"
#include "core/SecondaryNode.h"
#include "core/StringNode.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

StructType::StructType() = default;
StructType::~StructType() = default;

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
        params = jnew<HashTable<Node>>(i);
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
