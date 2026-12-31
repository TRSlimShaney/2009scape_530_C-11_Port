#include "script/ClientScriptList.h"

#include "client/Client.h"
#include <cstdint>
#include <utility>
#include <vector>

#include "cache/Js5.h"
#include "client/Archives.h"
#include "core/Buffer.h"
#include "core/Errors.h"
#include "script/ClientScript.h"
#include "ui/SmaaMenu.h"

namespace rt4 {


namespace {

enum { RETURN = 21, POP_INT = 38, POP_STRING = 39, FIRST_COMMAND = 100 };

// What an instruction with a small operand, or none, has in the file is one byte.
bool hasShortOperand(int opcode) { return opcode == RETURN || opcode == POP_INT || opcode == POP_STRING || opcode >= FIRST_COMMAND; }

} // namespace

ClientScriptList::ClientScriptList(Client& client) : client_(client) {}

Ref<ClientScript> ClientScriptList::get(int id) {
    Ref<ClientScript> script = scripts.get(id);
    if (script != nullptr) return script;
    script = client_.smaaMenu.script(id, decode(id));  // not in the original
    if (script == nullptr) return nullptr;
    script->id = id;
    scripts.put(script, id);
    return script;
}

// First come the name and the instructions, then the numbers of everything and the tables, whose size is at the end.
Ref<ClientScript> ClientScriptList::decode(int id) {
    Js5& archive = *client_.archives.all[Archives::SCRIPTS];
    if (id >= archive.capacity()) return nullptr;  // SmaaMenu's own
    const Array<int8_t> data = archive.fetchFile(id, 0);
    if (data == nullptr) return nullptr;
    const Ref<ClientScript> script = makeRef<ClientScript>();
    Buffer in(data);
    in.offset = data.length() - 2;
    const int instructionsEnd = data.length() - 2 - in.g2() - 12;
    in.offset = instructionsEnd;
    const int count = in.g4();
    if (count < 0 || count > instructionsEnd) throw Error("Bad number of instructions");
    script->intLocals = in.g2();
    script->stringLocals = in.g2();
    script->intArgs = in.g2();
    script->stringArgs = in.g2();
    script->switchTables = UniqueArray<ClientScript::SwitchTable>(in.g1());
    for (ClientScript::SwitchTable& table : script->switchTables) {
        for (int cases = in.g2(); cases > 0; cases--) {
            const int value = in.g4(), jump = in.g4();
            table.insert({value, jump});
        }
    }

    in.offset = 0;
    script->name = in.fastgjstr();
    script->opcodes = UniqueArray<uint16_t>(count);
    script->intOperands = UniqueArray<int>(count);
    std::vector<Text> texts;
    for (int i = 0; in.offset < instructionsEnd; i++) {
        const int opcode = in.g2();
        script->opcodes.at(i) = (uint16_t)opcode;
        if (opcode == ClientScript::PUSH_STRING) {
            script->intOperands.at(i) = (int)texts.size();
            texts.push_back(in.gjstr());
        } else {
            script->intOperands.at(i) = hasShortOperand(opcode) ? in.g1() : in.g4();
        }
    }
    script->texts = UniqueArray<Text>((int)texts.size());
    std::move(texts.begin(), texts.end(), script->texts.begin());
    return script;
}

} // namespace rt4
