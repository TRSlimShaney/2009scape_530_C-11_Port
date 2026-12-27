#include "script/ScriptRunner.h"

#include <string>

#include "core/Errors.h"
#include "client/Client.h"
#include "core/ErrorLog.h"
#include "core/Object.h"
#include "script/ClientScript.h"
#include "script/ClientScriptList.h"
#include "script/HookRequest.h"
#include "script/ScriptRun.h"
#include "ui/Chat.h"

namespace rt4 {

void ScriptRunner::run(Client& client, const HookRequest& request, int mostInstructions) {
    const ScriptCall arguments = request.arguments;
    if (arguments == nullptr || arguments.length() == 0 || !arguments[0].isNumber()) throw ArgumentError("a script call without a script");
    const Ref<ClientScript> script = client.scripts.get(arguments[0].number);
    if (script == nullptr) return;
    ScriptRun run(client, script);
    try {
        run.run(request, mostInstructions);
    } catch (const Error& ex) {
        const ClientScript& at = run.script();
        const bool hasName = at.name != nullptr;
        if (client.modeWhere != 0) client.chat.add("", 0, hasName ? "Clientscript error in: " + at.name : Text("Clientscript error - check log for details"));
        reportError("CS2 - scr:" + std::to_string(at.id) + " op:" + std::to_string(run.opcode()) + (hasName ? run.whereabouts().toUtf8() : std::string()), ex);
    }
}

} // namespace rt4
