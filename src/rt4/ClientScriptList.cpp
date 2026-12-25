// rt4/ClientScriptList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/ClientScriptList.h"

#include "rt4/Buffer.h"
#include "rt4/ClientScript.h"
#include "rt4/HashTable.h"
#include "rt4/IntNode.h"
#include "rt4/IntUtils.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/LruHashTable.h"
#include "rt4/Node.h"
#include "rt4/SecondaryNode.h"
#include "rt4/SmaaMenu.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ClientScriptList ------------------------------------------------------

jvm::Ref<LruHashTable> ClientScriptList::scripts;

ClientScriptList::ClientScriptList() {
}

ClientScriptList::~ClientScriptList() {
}

// client!hc.a (IB)Lclient!qc;
jvm::Ref<ClientScript> ClientScriptList::get(jint id) {
    jvm::Ref<ClientScript> script = jvm::jcast<ClientScript>(ClientScriptList::scripts->get((jlong)id));
    if (script != nullptr) {
        return script;
    }
    script = SmaaMenu::script(id, ClientScriptList::decode(id));  // not in Java
    if (script != nullptr) {
        ClientScriptList::scripts->put(script, (jlong)id);
    }
    return script;
}

jvm::Ref<ClientScript> ClientScriptList::decode(jint id) {
    if (id >= client::js5Archive12->capacity()) {
        return nullptr;  // SmaaMenu's own
    }
    jvm::JArray<jbyte> bytes = client::js5Archive12->fetchFile(id, 0);
    if (bytes == nullptr) {
        return nullptr;
    }
    jvm::Ref<ClientScript> script = jvm::jnew<ClientScript>();
    jvm::Ref<Buffer> buffer = jvm::jnew<Buffer>(bytes);
    buffer->offset = buffer->data.length() - 2;
    jint trailerLen = buffer->g2();
    jint trailerPos = buffer->data.length() - trailerLen - 12 - 2;
    buffer->offset = trailerPos;
    jint instructions = buffer->g4();
    script->intLocals = buffer->g2();
    script->stringLocals = buffer->g2();
    script->intArgs = buffer->g2();
    script->stringArgs = buffer->g2();
    jint switches = buffer->g1();
    if (switches > 0) {
        script->switchTables = jvm::JArray<jvm::Ref<HashTable> >(switches);
        for (jint i = 0; i < switches; i++) {
            jint cases = buffer->g2();
            jvm::Ref<HashTable> table = jvm::jnew<HashTable>(IntUtils::clp2(cases));
            script->switchTables[i] = table;
            while (cases-- > 0) {
                jint value = buffer->g4();
                jint offset = buffer->g4();
                table->put(jvm::jnew<IntNode>(offset), (jlong)value);
            }
        }
    }
    buffer->offset = 0;
    script->name = buffer->fastgjstr();
    script->opcodes = jvm::JArray<jint>(instructions);
    script->stringOperands = jvm::JArray<jvm::Ref<JagString> >(instructions);
    jint i = 0;
    script->intOperands = jvm::JArray<jint>(instructions);
    while (trailerPos > buffer->offset) {
        jint cases = buffer->g2();
        if (cases == 3) {
            script->stringOperands[i] = buffer->gjstr();
        } else if ((cases >= 100) || (cases == 21) || (cases == 38) || (cases == 39)) {
            script->intOperands[i] = buffer->g1();
        } else {
            script->intOperands[i] = buffer->g4();
        }
        script->opcodes[i++] = cases;
    }
    return script;
}

// static initializers, in Java's textual order
void ClientScriptList::clinit() {
    scripts = jvm::jnew<LruHashTable>(128);
}


} // namespace rt4
