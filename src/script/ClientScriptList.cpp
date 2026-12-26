#include "script/ClientScriptList.h"

#include <cstdint>

#include "cache/Js5.h"
#include "client/Archives.h"
#include "core/Array.h"
#include "core/Buffer.h"
#include "core/HashTable.h"
#include "core/IntNode.h"
#include "core/IntUtils.h"
#include "core/Text.h"
#include "core/LruHashTable.h"
#include "core/Node.h"
#include "core/SecondaryNode.h"
#include "script/ClientScript.h"
#include "ui/SmaaMenu.h"

namespace rt4 {

Ref<LruHashTable<ClientScript>> ClientScriptList::scripts = makeRef<LruHashTable<ClientScript>>(128);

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
    if (id >= Archives::all[Archives::SCRIPTS]->capacity()) {
        return nullptr;  // SmaaMenu's own
    }
    Array<int8_t> bytes = Archives::all[Archives::SCRIPTS]->fetchFile(id, 0);
    if (bytes == nullptr) {
        return nullptr;
    }
    Ref<ClientScript> script = makeRef<ClientScript>();
    Ref<Buffer> buffer = makeRef<Buffer>(bytes);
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
        script->switchTables = Array<Ref<HashTable<IntNode>>>(switches);
        for (int i = 0; i < switches; i++) {
            int cases = buffer->g2();
            Ref<HashTable<IntNode>> table = makeRef<HashTable<IntNode>>(ints::roundUpToPowerOf2(cases));
            script->switchTables[i] = table;
            while (cases-- > 0) {
                int value = buffer->g4();
                int offset = buffer->g4();
                table->put(makeRef<IntNode>(offset), (int64_t)value);
            }
        }
    }
    buffer->offset = 0;
    script->name = buffer->fastgjstr();
    script->opcodes = Array<int>(instructions);
    script->stringOperands = Array<Text>(instructions);
    int i = 0;
    script->intOperands = Array<int>(instructions);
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

} // namespace rt4
