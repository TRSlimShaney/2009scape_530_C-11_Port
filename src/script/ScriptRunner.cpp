#include "script/ScriptRunner.h"

#include "client/client.h"
#include "core/ErrorLog.h"
#include "script/ClientScript.h"
#include "script/ClientScriptList.h"
#include "script/HookRequest.h"
#include "script/ScriptRun.h"
#include "ui/Chat.h"

namespace rt4 {

void ScriptRunner::run(const Ref<HookRequest>& request, int mostInstructions) {
    const ScriptCall arguments = request->arguments;
    if (!arguments[0].isNumber()) throw jvm::IllegalArgumentException("a script call without a script");
    const Ref<ClientScript> script = ClientScriptList::get(arguments[0].number);
    if (script == nullptr) return;
    ScriptRun run(script);
    try {
        run.run(*request, mostInstructions);
    } catch (const jvm::Exception& ex) {
        const ClientScript& at = run.script();
        const bool hasName = at.name != nullptr;
        if (client::modeWhere != 0) Chat::add("", 0, hasName ? "Clientscript error in: " + at.name : Text("Clientscript error - check log for details"));
        reportError("CS2 - scr:" + std::to_string(at.key) + " op:" + std::to_string(run.opcode()) + (hasName ? run.whereabouts().toUtf8() : std::string()), ex);
    }
}

} // namespace rt4
