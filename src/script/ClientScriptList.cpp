#include "script/ClientScriptList.h"

#include "cache/Js5.h"
#include "client/client.h"
#include "core/Buffer.h"
#include "core/HashTable.h"
#include "core/IntNode.h"
#include "core/IntUtils.h"
#include "core/JagString.h"
#include "core/LruHashTable.h"
#include "core/Node.h"
#include "core/SecondaryNode.h"
#include "script/ClientScript.h"
#include "ui/SmaaMenu.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<LruHashTable<ClientScript>> ClientScriptList::scripts;

Ref<ClientScript> ClientScriptList::get(int id) {
    Ref<ClientScript> script = scripts->get((int64_t)id);
    if (script != nullptr) {
        return script;
    }
    script = SmaaMenu::script(id, ClientScriptList::decode(id));  // not in Java
    if (script != nullptr) {
        scripts->put(script, (int64_t)id);
    }
    return script;
}

Ref<ClientScript> ClientScriptList::decode(int id) {
    if (id >= client::js5Archive12->capacity()) {
        return nullptr;  // SmaaMenu's own
    }
    JArray<int8_t> bytes = client::js5Archive12->fetchFile(id, 0);
    if (bytes == nullptr) {
        return nullptr;
    }
    Ref<ClientScript> script = jnew<ClientScript>();
    Ref<Buffer> buffer = jnew<Buffer>(bytes);
    buffer->offset = buffer->data.length() - 2;
    int trailerLen = buffer->g2();
    int trailerPos = buffer->data.length() - trailerLen - 12 - 2;
    buffer->offset = trailerPos;
    int instructions = buffer->g4();
    script->intLocals = buffer->g2();
    script->stringLocals = buffer->g2();
    script->intArgs = buffer->g2();
    script->stringArgs = buffer->g2();
    int switches = buffer->g1();
    if (switches > 0) {
        script->switchTables = JArray<Ref<HashTable<IntNode>>>(switches);
        for (int i = 0; i < switches; i++) {
            int cases = buffer->g2();
            Ref<HashTable<IntNode>> table = jnew<HashTable<IntNode>>(IntUtils::clp2(cases));
            script->switchTables[i] = table;
            while (cases-- > 0) {
                int value = buffer->g4();
                int offset = buffer->g4();
                table->put(jnew<IntNode>(offset), (int64_t)value);
            }
        }
    }
    buffer->offset = 0;
    script->name = buffer->fastgjstr();
    script->opcodes = JArray<int>(instructions);
    script->stringOperands = JArray<Ref<JagString>>(instructions);
    int i = 0;
    script->intOperands = JArray<int>(instructions);
    while (trailerPos > buffer->offset) {
        int cases = buffer->g2();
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

void ClientScriptList::clinit() {
    scripts = jnew<LruHashTable<ClientScript>>(128);
}

} // namespace rt4
