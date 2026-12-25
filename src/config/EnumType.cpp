#include "config/EnumType.h"

#include "core/Buffer.h"
#include "core/EnumStringEntry.h"
#include "core/HashTable.h"
#include "core/IntNode.h"
#include "core/IntUtils.h"
#include "core/Text.h"
#include "core/Node.h"
#include "core/SecondaryNode.h"
#include "core/StringNode.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

EnumType::EnumType() {
    defaultString = "null";
}

EnumType::~EnumType() = default;

void EnumType::decodeField(int field, Buffer& buffer) {
    if (field == 1) {
        keyType = buffer.g1();
    } else if (field == 2) {
        valueType = buffer.g1();
    } else if (field == 3) {
        defaultString = buffer.gjstr();
    } else if (field == 4) {
        defaultInt = buffer.g4();
    } else if ((field == 5) || (field == 6)) {
        int size = buffer.g2();
        table = makeRef<HashTable<Node>>(IntUtils::clp2(size));
        for (int i = 0; i < size; i++) {
            int key = buffer.g4();
            Ref<Node> node;
            if (field == 5) {
                node = makeRef<StringNode>(buffer.gjstr());
            } else {
                node = makeRef<IntNode>(buffer.g4());
            }
            table->put(node, (int64_t)key);
        }
    }
}

Text EnumType::getString(int key) {
    if (table == nullptr) {
        return defaultString;
    } else {
        Ref<StringNode> node = castRef<StringNode>(table->get((int64_t)key));
        return node == nullptr ? defaultString : node->value;
    }
}

bool EnumType::containsValue(Text value) {
    if (table == nullptr) {
        return false;
    }
    if (inverseTable == nullptr) {
        inverseStrings();
    }
    for (Ref<EnumStringEntry> node = castRef<EnumStringEntry>(inverseTable->get(value.hash64())); node != nullptr; node = castRef<EnumStringEntry>(inverseTable->nextWithKey())) {
        if (node->value == value) {
            return true;
        }
    }
    return false;
}

void EnumType::inverseStrings() {
    inverseTable = makeRef<HashTable<Node>>(table->getBucketCount());
    for (Ref<StringNode> node = castRef<StringNode>(table->head()); node != nullptr; node = castRef<StringNode>(table->next())) {
        Ref<EnumStringEntry> entry = makeRef<EnumStringEntry>(node->value, (int)node->key);
        inverseTable->put(entry, node->value.hash64());
    }
}

int EnumType::getInt(int key) {
    if (table == nullptr) {
        return defaultInt;
    } else {
        Ref<IntNode> node = castRef<IntNode>(table->get((int64_t)key));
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
    Ref<IntNode> node = castRef<IntNode>(inverseTable->get((int64_t)value));
    return node != nullptr;
}

void EnumType::inverseInts() {
    inverseTable = makeRef<HashTable<Node>>(table->getBucketCount());
    for (Ref<IntNode> node = castRef<IntNode>(table->head()); node != nullptr; node = castRef<IntNode>(table->next())) {
        Ref<IntNode> inverseNode = makeRef<IntNode>((int)node->key);
        inverseTable->put(inverseNode, (int64_t)node->value);
    }
}

} // namespace rt4
