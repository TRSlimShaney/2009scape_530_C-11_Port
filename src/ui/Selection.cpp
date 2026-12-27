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

void runHook(const Ref<Component>& component, const ScriptCall& call) {
    if (call != nullptr) ScriptRunner::run(HookRequest(component, call));
}

} // namespace

void Selection::pickItem(int inventory, int slot, int item) {
    cancel();
    kind = ITEM;
    inventoryId = inventory;
    itemSlot = slot;
    itemId = item;
    itemName = Text(MiniMenu::ITEM_COLOR) + theClient().objTypes.get(item)->name + "<col=ffffff>";
    theClient().interfaces.redraw(*theClient().interfaces.getComponent(inventory));
}

struct Selection::Hidden {
    int param = -1;  // that what it's used on needs to have, or -1
};

namespace {

typedef Selection::Hidden Hidden;

} // namespace

Selection::Selection() : hidden(new Hidden()) {}
Selection::~Selection() = default;

void Selection::pick(const Component& picked) {
    Hidden& my = *hidden;
    cancel();
    const Ref<Component> component = theClient().interfaces.getComponent(picked.id, picked.childId);
    if (component == nullptr) return;
    const ServerActiveProperties properties = theClient().interfaces.getServerActiveProperties(*component);
    const int targetCursor = component->targetCursor, defaultCursor = component->defaultTargetCursor;
    runHook(component, component->onUse);
    kind = COMPONENT;
    componentId = component->id;
    childId = component->childId;
    targets = properties.getTargetMask();
    my.param = properties.targetParam;
    cursor = targetCursor;
    theClient().miniMenu.defaultCursor = defaultCursor;
    verb = verbOf(*component);
    if (verb == nullptr) verb = "Null";
    name = (component->isNewer ? component->optionBase : "<col=00ff00>" + component->useName) + "<col=ffffff>";
    theClient().interfaces.redraw(*component);
}

void Selection::cancel() {
    if (kind == ITEM) {
        const Ref<Component> inventory = theClient().interfaces.getComponent(inventoryId);
        if (inventory != nullptr) theClient().interfaces.redraw(*inventory);
    } else if (kind == COMPONENT) {
        const Ref<Component> component = theClient().interfaces.getComponent(componentId, childId);
        if (component != nullptr) {
            runHook(component, component->onUseWith);
            theClient().interfaces.redraw(*component);
        }
        theClient().miniMenu.defaultCursor = -1;
    }
    kind = NONE;
}

void Selection::clear() { kind = NONE; }

bool Selection::isUsableOn(Target target, const ParamTable& params) {
    Hidden& my = *hidden;
    if (!isUsableOn(target)) return false;
    if (my.param == -1) return true;
    const int usual = theClient().paramTypes.get(my.param)->defaultInt;
    return params.getInt(my.param, usual) != usual;
}

Text Selection::verbOf(const Component& component) {
    if (theClient().interfaces.getServerActiveProperties(component).getTargetMask() == 0) return nullptr;
    if (component.useVerb != nullptr && component.useVerb.trim().length() > 0) return component.useVerb;
    return theClient().cheats.qaOpTest ? Text("Hidden-use") : Text(nullptr);
}

} // namespace rt4
