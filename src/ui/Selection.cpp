#include "ui/Selection.h"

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

int s_param = -1;  // that what it's used on needs to have, or -1

void runHook(const Ref<Component>& component, const ScriptCall& call) {
    if (call == nullptr) return;
    const Ref<HookRequest> request = makeRef<HookRequest>();
    request->source = component;
    request->arguments = call;
    ScriptRunner::run(request);
}

} // namespace

Selection::Kind Selection::kind = NONE;
int Selection::itemId = 0, Selection::itemSlot = 0, Selection::inventoryId = 0;
Text Selection::itemName;
int Selection::componentId = 0, Selection::childId = -1;
int Selection::targets = 0;
int Selection::cursor = 0;
Text Selection::verb, Selection::name;

void Selection::pickItem(int inventory, int slot, int item) {
    cancel();
    kind = ITEM;
    inventoryId = inventory;
    itemSlot = slot;
    itemId = item;
    itemName = Text(MiniMenu::ITEM_COLOR) + ObjTypeList::get(item)->name + "<col=ffffff>";
    InterfaceList::redraw(InterfaceList::getComponent(inventory));
}

void Selection::pick(const Component& picked) {
    cancel();
    const Ref<Component> component = InterfaceList::getComponent(picked.id, picked.createdComponentId);
    if (component == nullptr) return;
    const Ref<ServerActiveProperties> properties = InterfaceList::getServerActiveProperties(*component);
    const int targetCursor = component->targetCursor, defaultCursor = component->defaultTargetCursor;
    runHook(component, component->onUse);
    kind = COMPONENT;
    componentId = component->id;
    childId = component->createdComponentId;
    targets = properties->getTargetMask();
    s_param = properties->targetParam;
    cursor = targetCursor;
    MiniMenu::defaultCursor = defaultCursor;
    verb = verbOf(*component);
    if (verb == nullptr) verb = "Null";
    name = (component->if3 ? component->optionBase : "<col=00ff00>" + component->optionSuffix) + "<col=ffffff>";
    InterfaceList::redraw(component);
}

void Selection::cancel() {
    if (kind == ITEM) {
        const Ref<Component> inventory = InterfaceList::getComponent(inventoryId);
        if (inventory != nullptr) InterfaceList::redraw(inventory);
    } else if (kind == COMPONENT) {
        const Ref<Component> component = InterfaceList::getComponent(componentId, childId);
        if (component != nullptr) {
            runHook(component, component->onUseWith);
            InterfaceList::redraw(component);
        }
        MiniMenu::defaultCursor = -1;
    }
    kind = NONE;
}

void Selection::clear() { kind = NONE; }

bool Selection::isUsableOn(Target target, const ParamTable& params) {
    if (!isUsableOn(target)) return false;
    if (s_param == -1) return true;
    const int usual = ParamTypeList::get(s_param)->defaultInt;
    return params.getInt(s_param, usual) != usual;
}

Text Selection::verbOf(const Component& component) {
    if (InterfaceList::getServerActiveProperties(component)->getTargetMask() == 0) return nullptr;
    if (component.optionCircumfix != nullptr && component.optionCircumfix.trim().length() > 0) return component.optionCircumfix;
    return Cheat::qaOpTest ? Text("Hidden-use") : Text(nullptr);
}

} // namespace rt4
