#include "rt4/EnumType.h"

#include "rt4/Buffer.h"
#include "rt4/EnumStringEntry.h"
#include "rt4/HashTable.h"
#include "rt4/IntNode.h"
#include "rt4/IntUtils.h"
#include "rt4/JagString.h"
#include "rt4/Node.h"
#include "rt4/SecondaryNode.h"
#include "rt4/StringNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

Ref<JagString> EnumType::NULL_;

EnumType::EnumType() {
    defaultString = NULL_;
}

EnumType::~EnumType() {
}

void EnumType::decode(int opcode, Ref<Buffer> buf) {
    if (opcode == 1) {
        keyType = buf->g1();
    } else if (opcode == 2) {
        valueType = buf->g1();
    } else if (opcode == 3) {
        defaultString = buf->gjstr();
    } else if (opcode == 4) {
        defaultInt = buf->g4();
    } else if ((opcode == 5) || (opcode == 6)) {
        int size = buf->g2();
        table = jnew<HashTable>(IntUtils::clp2(size));
        for (int i = 0; i < size; i++) {
            int key = buf->g4();
            Ref<Node> node;
            if (opcode == 5) {
                node = jnew<StringNode>(buf->gjstr());
            } else {
                node = jnew<IntNode>(buf->g4());
            }
            table->put(node, (int64_t)key);
        }
    }
}

Ref<JagString> EnumType::getString(int key) {
    if (table == nullptr) {
        return defaultString;
    } else {
        Ref<StringNode> node = jcast<StringNode>(table->get((int64_t)key));
        return node == nullptr ? defaultString : node->value;
    }
}

bool EnumType::containsValue(Ref<JagString> value) {
    if (table == nullptr) {
        return false;
    }
    if (inverseTable == nullptr) {
        inverseStrings();
    }
    for (Ref<EnumStringEntry> node = jcast<EnumStringEntry>(inverseTable->get(value->longHashCode())); node != nullptr; node = jcast<EnumStringEntry>(inverseTable->nextWithKey())) {
        if (node->value->strEquals(value)) {
            return true;
        }
    }
    return false;
}

void EnumType::inverseStrings() {
    inverseTable = jnew<HashTable>(table->getBucketCount());
    for (Ref<StringNode> node = jcast<StringNode>(table->head()); node != nullptr; node = jcast<StringNode>(table->next())) {
        Ref<EnumStringEntry> entry = jnew<EnumStringEntry>(node->value, (int)node->key);
        inverseTable->put(entry, node->value->longHashCode());
    }
}

int EnumType::getInt(int key) {
    if (table == nullptr) {
        return defaultInt;
    } else {
        Ref<IntNode> node = jcast<IntNode>(table->get((int64_t)key));
        return node == nullptr ? defaultInt : node->value;
    }
}

bool EnumType::containsValue(int value) {
    if (table == nullptr) {
        return false;
    }
    if (inverseTable == nullptr) {
        inverseInts();
    }
    Ref<IntNode> node = jcast<IntNode>(inverseTable->get((int64_t)value));
    return node != nullptr;
}

void EnumType::inverseInts() {
    inverseTable = jnew<HashTable>(table->getBucketCount());
    for (Ref<IntNode> node = jcast<IntNode>(table->head()); node != nullptr; node = jcast<IntNode>(table->next())) {
        Ref<IntNode> inverseNode = jnew<IntNode>((int)node->key);
        inverseTable->put(inverseNode, (int64_t)node->value);
    }
}

void EnumType::decode(Ref<Buffer> buf) {
    while (true) {
        int opcode = buf->g1();
        if (opcode == 0) {
            return;
        }
        decode(opcode, buf);
    }
}

// static initializers, in Java's textual order
void EnumType::clinit() {
    NULL_ = JagString::parse(jvm::String("null"));
}

} // namespace rt4
