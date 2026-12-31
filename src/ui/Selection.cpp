#include "ui/Selection.h"

#include "client/Client.h"
#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "config/ParamType.h"
#include "config/ParamTypeList.h"
#include "config/ServerActiveProperties.h"
#include "script/HookRequest.h"
#include "script/ScriptRunner.h"
#include "ui/Cheat.h"
#include "ui/Component.h"
#include "ui/InterfaceList.h"
#include "ui/MiniMenu.h"

namespace rt4 {

namespace {

void runHook(Client& client, const Ref<Component>& component, const ScriptCall& call) {
    if (call != nullptr) ScriptRunner::run(client, HookRequest(component, call));
}

} // namespace

void Selection::pickItem(int inventory, int slot, int item) {
    cancel();
    kind = ITEM;
    inventoryId = inventory;
    itemSlot = slot;
    itemId = item;
    itemName = Text(MiniMenu::ITEM_COLOR) + client_.objTypes.get(item)->name + "<col=ffffff>";
    client_.interfaces.redraw(*client_.interfaces.getComponent(inventory));
}

struct Selection::Hidden {
    int param = -1;  // that what it's used on needs to have, or -1
};

namespace {

typedef Selection::Hidden Hidden;

} // namespace

Selection::Selection(Client& client) : client_(client), hidden(new Hidden()) {}
Selection::~Selection() = default;

void Selection::pick(const Component& picked) {
    Hidden& my = *hidden;
    cancel();
    const Ref<Component> component = client_.interfaces.getComponent(picked.id, picked.childId);
    if (component == nullptr) return;
    const ServerActiveProperties properties = client_.interfaces.getServerActiveProperties(*component);
    const int targetCursor = component->use->cursor, defaultCursor = component->use->defaultCursor;
    runHook(client_, component, component->scripts.get(ScriptCalls::USE));
    kind = COMPONENT;
    componentId = component->id;
    childId = component->childId;
    targets = properties.getTargetMask();
    my.param = properties.targetParam;
    cursor = targetCursor;
    client_.miniMenu.defaultCursor = defaultCursor;
    verb = verbOf(*component);
    if (verb == nullptr) verb = "Null";
    name = (component->isNewer ? component->handling->optionBase : "<col=00ff00>" + component->use->name) + "<col=ffffff>";
    client_.interfaces.redraw(*component);
}

void Selection::cancel() {
    if (kind == ITEM) {
        const Ref<Component> inventory = client_.interfaces.getComponent(inventoryId);
        if (inventory != nullptr) client_.interfaces.redraw(*inventory);
    } else if (kind == COMPONENT) {
        const Ref<Component> component = client_.interfaces.getComponent(componentId, childId);
        if (component != nullptr) {
            runHook(client_, component, component->scripts.get(ScriptCalls::USE_WITH));
            client_.interfaces.redraw(*component);
        }
        client_.miniMenu.defaultCursor = -1;
    }
    kind = NONE;
}

void Selection::clear() { kind = NONE; }

bool Selection::isUsableOn(Target target, const ParamTable& params) {
    Hidden& my = *hidden;
    if (!isUsableOn(target)) return false;
    if (my.param == -1) return true;
    const int usual = client_.paramTypes.get(my.param)->defaultInt;
    return params.getInt(my.param, usual) != usual;
}

Text Selection::verbOf(const Component& component) {
    if (client_.interfaces.getServerActiveProperties(component).getTargetMask() == 0) return nullptr;
    if (component.use->verb != nullptr && component.use->verb.trim().length() > 0) return component.use->verb;
    return client_.cheats.qaOpTest ? Text("Hidden-use") : Text(nullptr);
}

} // namespace rt4
