// rt4/EnumType.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- EnumType --------------------------------------------------------------

jvm::Ref<JagString> EnumType::NULL_;

EnumType::EnumType() {
    this->defaultString = EnumType::NULL_;  // field initializer
}

EnumType::~EnumType() {
}

// client!ml.a (ILclient!wa;B)V
void EnumType::decode(jint opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 1) {
        this->keyType = buf->g1();
    } else if (opcode == 2) {
        this->valueType = buf->g1();
    } else if (opcode == 3) {
        this->defaultString = buf->gjstr();
    } else if (opcode == 4) {
        this->defaultInt = buf->g4();
    } else if ((opcode == 5) || (opcode == 6)) {
        jint size = buf->g2();
        this->table = jvm::jnew<HashTable>(IntUtils::clp2(size));
        for (jint i = 0; i < size; i++) {
            jint key = buf->g4();
            jvm::Ref<Node> node;
            if (opcode == 5) {
                node = jvm::jnew<StringNode>(buf->gjstr());
            } else {
                node = jvm::jnew<IntNode>(buf->g4());
            }
            this->table->put(node, (jlong)key);
        }
    }
}

// client!ml.a (IB)Lclient!na;
jvm::Ref<JagString> EnumType::getString(jint key) {
    if (this->table == nullptr) {
        return this->defaultString;
    } else {
        jvm::Ref<StringNode> node = jvm::jcast<StringNode>(this->table->get((jlong)key));
        return node == nullptr ? this->defaultString : node->value;
    }
}

// client!ml.b (Lclient!na;I)Z
jboolean EnumType::containsValue(jvm::Ref<JagString> value) {
    if (this->table == nullptr) {
        return false;
    }
    if (this->inverseTable == nullptr) {
        this->inverseStrings();
    }
    for (jvm::Ref<EnumStringEntry> node = jvm::jcast<EnumStringEntry>(this->inverseTable->get(value->longHashCode())); node != nullptr; node = jvm::jcast<EnumStringEntry>(this->inverseTable->nextWithKey())) {
        if (node->value->strEquals(value)) {
            return true;
        }
    }
    return false;
}

// client!ml.d (I)V
void EnumType::inverseStrings() {
    this->inverseTable = jvm::jnew<HashTable>(this->table->getBucketCount());
    for (jvm::Ref<StringNode> node = jvm::jcast<StringNode>(this->table->head()); node != nullptr; node = jvm::jcast<StringNode>(this->table->next())) {
        jvm::Ref<EnumStringEntry> entry = jvm::jnew<EnumStringEntry>(node->value, (jint)node->key);
        this->inverseTable->put(entry, node->value->longHashCode());
    }
}

// client!ml.c (II)I
jint EnumType::getInt(jint key) {
    if (this->table == nullptr) {
        return this->defaultInt;
    } else {
        jvm::Ref<IntNode> node = jvm::jcast<IntNode>(this->table->get((jlong)key));
        return node == nullptr ? this->defaultInt : node->value;
    }
}

// client!ml.d (II)Z
jboolean EnumType::containsValue(jint value) {
    if (this->table == nullptr) {
        return false;
    }
    if (this->inverseTable == nullptr) {
        this->inverseInts();
    }
    jvm::Ref<IntNode> node = jvm::jcast<IntNode>(this->inverseTable->get((jlong)value));
    return node != nullptr;
}

// client!ml.e (I)V
void EnumType::inverseInts() {
    this->inverseTable = jvm::jnew<HashTable>(this->table->getBucketCount());
    for (jvm::Ref<IntNode> node = jvm::jcast<IntNode>(this->table->head()); node != nullptr; node = jvm::jcast<IntNode>(this->table->next())) {
        jvm::Ref<IntNode> inverseNode = jvm::jnew<IntNode>((jint)node->key);
        this->inverseTable->put(inverseNode, (jlong)node->value);
    }
}

// client!ml.a (Lclient!wa;I)V
void EnumType::decode(jvm::Ref<Buffer> buf) {
    while (true) {
        jint opcode = buf->g1();
        if (opcode == 0) {
            return;
        }
        this->decode(opcode, buf);
    }
}

// static initializers, in Java's textual order
void EnumType::clinit() {
    NULL_ = JagString::parse(jvm::String("null"));
}


} // namespace rt4
