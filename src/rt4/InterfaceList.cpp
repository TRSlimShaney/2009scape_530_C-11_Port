#include "rt4/InterfaceList.h"

#include "rt4/Buffer.h"
#include "rt4/Camera.h"
#include "rt4/Chat.h"
#include "rt4/Cheat.h"
#include "rt4/ClanChat.h"
#include "rt4/ClientProt.h"
#include "rt4/Component.h"
#include "rt4/ComponentPointer.h"
#include "rt4/Cs1ScriptRunner.h"
#include "rt4/CursorType.h"
#include "rt4/CursorTypeList.h"
#include "rt4/Flames.h"
#include "rt4/FogManager.h"
#include "rt4/Font.h"
#include "rt4/Fonts.h"
#include "rt4/FriendsList.h"
#include "rt4/GameShell.h"
#include "rt4/GlRaster.h"
#include "rt4/GlRenderer.h"
#include "rt4/HashTable.h"
#include "rt4/HashTableIterator.h"
#include "rt4/HookRequest.h"
#include "rt4/Inv.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/Keyboard.h"
#include "rt4/LinkedList.h"
#include "rt4/LocalizedText.h"
#include "rt4/LoginManager.h"
#include "rt4/MiniMenu.h"
#include "rt4/Mouse.h"
#include "rt4/MouseWheel.h"
#include "rt4/Node.h"
#include "rt4/PadFocus.h"
#include "rt4/PathingEntity.h"
#include "rt4/Player.h"
#include "rt4/PlayerList.h"
#include "rt4/PlayerSkillXpTable.h"
#include "rt4/Preferences.h"
#include "rt4/PrivilegedRequest.h"
#include "rt4/Protocol.h"
#include "rt4/ScriptRunner.h"
#include "rt4/SeqType.h"
#include "rt4/SeqTypeList.h"
#include "rt4/ServerActiveProperties.h"
#include "rt4/SignLink.h"
#include "rt4/SmaaMenu.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/SoftwareSprite.h"
#include "rt4/Sprite.h"
#include "rt4/StockMarketManager.h"
#include "rt4/VarcDomain.h"
#include "rt4/VarpDomain.h"
#include "rt4/WorldMap.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<LinkedList> InterfaceList::lowPriorityRequests;
jvm::JArray<bool> InterfaceList::rectangleRedraw;
jvm::JArray<int> InterfaceList::keyChars;
jvm::JArray<int> InterfaceList::keyCodes;
jvm::Ref<HashTable> InterfaceList::properties;
jvm::JArray<int> InterfaceList::rectangleX;
jvm::JArray<int> InterfaceList::rectangleY;
jvm::JArray<int> InterfaceList::rectangleWidth;
jvm::JArray<int> InterfaceList::rectangleHeight;
jvm::JArray<bool> InterfaceList::rectangleDirty;
jvm::Ref<JagString> InterfaceList::HIDDEN_OPTION_PREFIX;
jvm::Ref<LinkedList> InterfaceList::mediumPriorityRequests;
jvm::Ref<LinkedList> InterfaceList::highPriorityRequests;
jvm::JArray<bool> InterfaceList::rectangleDirtySnapshot;
int InterfaceList::rectangles = 0;
int InterfaceList::topLevelInterface = -1;
jvm::Ref<Js5> InterfaceList::spriteProvider;
jvm::Ref<Js5> InterfaceList::fontProvider;
jvm::Ref<Js5> InterfaceList::interfaceProvider;
jvm::Ref<Js5> InterfaceList::modelProvider;
jvm::JArray<jvm::JArray<jvm::Ref<Component> > > InterfaceList::components;
jvm::JArray<bool> InterfaceList::interfaceLoaded;
int InterfaceList::keyQueueSize = 0;
int InterfaceList::transmitTimer = 1;
int InterfaceList::miscTransmitAt = 0;
jvm::Ref<HashTable> InterfaceList::openInterfaces;
jvm::Ref<Component> InterfaceList::gameViewportComponent;
jvm::Ref<Component> InterfaceList::clickedInventoryComponent;
jvm::Ref<Component> InterfaceList::mouseOverInventoryInterface;
int InterfaceList::clickedInventoryComponentY = 0;
jvm::Ref<Component> InterfaceList::dragTargetComponent;
int InterfaceList::menuWidth;
int InterfaceList::menuHeight;
int InterfaceList::menuY;
int InterfaceList::dragParentY = -1;
int InterfaceList::clickedInventoryComponentCycle = 0;
int InterfaceList::clickedInventoryComponentX = 0;
jvm::Ref<Component> InterfaceList::hoveredComponent;
int InterfaceList::menuX;
bool InterfaceList::dragParentFound = false;
int InterfaceList::mouseOverInventoryObjectIndex = 0;
bool InterfaceList::draggingClickedInventoryObject = false;
int InterfaceList::viewportX = -1;
int InterfaceList::currentRenderLoop = -2;
int InterfaceList::worldMapDragStartX;
int InterfaceList::worldMapDragStartY;
int InterfaceList::dragSourceY = -1;
int InterfaceList::worldMapDragState = 0;
int InterfaceList::dragSourceX = -1;
int InterfaceList::scrollbarDragMargin = 0;
bool InterfaceList::scrollbarDragging = false;
bool InterfaceList::dragSourceFound = false;
int InterfaceList::currentCursorId = -1;
int InterfaceList::clickOffsetX;
bool InterfaceList::useStyledMenu = false;

InterfaceList::InterfaceList() {
}

InterfaceList::~InterfaceList() {
}

void InterfaceList::init(jvm::Ref<Js5> fontProvider, jvm::Ref<Js5> spriteProvider, jvm::Ref<Js5> interfaceProvider, jvm::Ref<Js5> modelProvider) {
    InterfaceList::spriteProvider = spriteProvider;
    InterfaceList::fontProvider = fontProvider;
    InterfaceList::interfaceProvider = interfaceProvider;
    InterfaceList::modelProvider = modelProvider;
    components = jvm::JArray<jvm::JArray<jvm::Ref<Component> > >(interfaceProvider->capacity());
    interfaceLoaded = jvm::JArray<bool>(interfaceProvider->capacity());
}

void InterfaceList::unload(int interfaceId) {
    if ((interfaceId == -1) || !interfaceLoaded[interfaceId]) {
        return;
    }
    interfaceProvider->discardUnpacked(interfaceId);
    if (components[interfaceId] == nullptr) {
        return;
    }
    bool canUnload = true;
    for (int i = 0; i < components[interfaceId].length(); i++) {
        if (components[interfaceId][i] != nullptr) {
            if (components[interfaceId][i]->type == 2) {
                canUnload = false;
            } else {
                components[interfaceId][i] = nullptr;
            }
        }
    }
    if (canUnload) {
        components[interfaceId] = nullptr;
    }
    interfaceLoaded[interfaceId] = false;
}

bool InterfaceList::load(int interfaceId) {
    if (interfaceLoaded[interfaceId]) {
        return true;
    }
    if (interfaceProvider->isGroupReady(interfaceId)) {
        int fileCount = interfaceProvider->getGroupCapacity(interfaceId);
        if (fileCount == 0) {
            interfaceLoaded[interfaceId] = true;
            return true;
        }
        if (components[interfaceId] == nullptr) {
            components[interfaceId] = jvm::JArray<jvm::Ref<Component> >(fileCount);
        }
        for (int i = 0; i < fileCount; i++) {
            if (components[interfaceId][i] == nullptr) {
                jvm::JArray<int8_t> data = interfaceProvider->fetchFile(interfaceId, i);
                if (data != nullptr) {
                    jvm::Ref<Component> component = components[interfaceId][i] = jvm::jnew<Component>();
                    component->id = i + (interfaceId << 16);
                    if (data[0] == -1) {
                        component->decodeIf3(jvm::jnew<Buffer>(data));
                    } else {
                        component->decodeIf1(jvm::jnew<Buffer>(data));
                    }
                }
            }
        }
        SmaaMenu::addComponents(interfaceId);  // not in Java
        interfaceLoaded[interfaceId] = true;
        return true;
    } else {
        return false;
    }
}

void InterfaceList::reset() {
    components = jvm::JArray<jvm::JArray<jvm::Ref<Component> > >(interfaceProvider->capacity());
    interfaceLoaded = jvm::JArray<bool>(interfaceProvider->capacity());
}

void InterfaceList::redrawActiveInterfaces() {
    for (jvm::Ref<ComponentPointer> ptr = jvm::jcast<ComponentPointer>(openInterfaces->head()); ptr != nullptr; ptr = jvm::jcast<ComponentPointer>(openInterfaces->next())) {
        int interfaceId = ptr->interfaceId;
        if (load(interfaceId)) {
            bool isIf3 = true;
            jvm::JArray<jvm::Ref<Component> > comps = components[interfaceId];
            int parentId = 0;
            for (parentId = 0; parentId < comps.length(); parentId++) {
                if (comps[parentId] != nullptr) {
                    isIf3 = comps[parentId]->if3;
                    break;
                }
            }
            if (!isIf3) {
                parentId = (int)ptr->key;
                jvm::Ref<Component> parent = getComponent(parentId);
                if (parent != nullptr) {
                    redraw(parent);
                }
            }
        }
    }
}

void InterfaceList::fullRedrawAllInterfaces() {
    for (int i = 0; i < components.length(); i++) {
        if (components[i] == nullptr) {
            load(i);
        }
        if (components[i] == nullptr) {
            continue;
        }
        for (int j = 0; j < components[i].length(); j++) {
            if (components[i][j] != nullptr) {
                redraw(components[i][j]);
            }
        }
    }
}

jvm::Ref<Component> InterfaceList::getComponent(int id) {
    try {
        int parent = id >> 16;
        int child = id & 0xFFFF;
        if ((components.length() <= parent) || (parent < 0)) {
            return nullptr;
        }
        if ((components[parent] == nullptr) || (components[parent].length() <= child) || (components[parent][child] == nullptr)) {
            bool success = load(parent);
            if (!success) {
                return nullptr;
            }
        }
        if (components[parent].length() <= child) {
            return nullptr;
        }
        return components[parent][child];
    } catch (const jvm::Exception& ex) {
        jvm::printStackTrace(ex);
        return nullptr;
    }
}

jvm::Ref<ServerActiveProperties> InterfaceList::getServerActiveProperties(jvm::Ref<Component> component) {
    jvm::Ref<ServerActiveProperties> props = jvm::jcast<ServerActiveProperties>(properties->get(((int64_t)component->id << 32) + (int64_t)component->createdComponentId));
    return props == nullptr ? component->properties : props;
}

void InterfaceList::redraw(jvm::Ref<Component> component) {
    if (currentRenderLoop == component->rectangleLoop) {
        rectangleDirty[component->rectangle] = true;
    }
}

jvm::Ref<JagString> InterfaceList::getOp(jvm::Ref<Component> component, int opIndex) {
    if (!getServerActiveProperties(component)->isButtonEnabled(opIndex) && component->onOptionClick == nullptr) {
        return nullptr;
    } else if ((component->ops == nullptr) || (component->ops.length() <= opIndex) || (component->ops[opIndex] == nullptr) || (component->ops[opIndex]->trim()->length() == 0)) {
        return Cheat::qaOpTest ? JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{HIDDEN_OPTION_PREFIX, JagString::parseInt(opIndex)}) : jvm::Ref<JagString>();
    } else {
        return component->ops[opIndex];
    }
}

jvm::Ref<Component> InterfaceList::getComponent(int parentId, int childId) {
    jvm::Ref<Component> parent = getComponent(parentId);
    if (childId == -1) {
        return parent;
    } else if ((parent == nullptr) || (parent->createdComponents == nullptr) || (parent->createdComponents.length() <= childId)) {
        return nullptr;
    } else {
        return parent->createdComponents[childId];
    }
}

void InterfaceList::resetAnimations(int interfaceId) {
    if (!load(interfaceId)) {
        return;
    }
    jvm::JArray<jvm::Ref<Component> > children = components[interfaceId];
    for (int i = 0; i < children.length(); i++) {
        jvm::Ref<Component> child = children[i];
        if (child != nullptr) {
            child->seqNextFrame = 1;
            child->seqFrame = 0;
            child->seqCycle = 0;
        }
    }
}

void InterfaceList::layoutTopLevel(bool forceResize) {
    layoutInterface(GameShell::canvasHeight, forceResize, topLevelInterface, GameShell::canvasWidth);
}

void InterfaceList::layoutInterface(int height, bool forceResize, int interfaceId, int width) {
    if (load(interfaceId)) {
        layoutComponents(-1, forceResize, width, height, components[interfaceId]);
    }
}

void InterfaceList::layoutComponent(jvm::Ref<Component> component, bool forceResize) {
    int scrollW = component->scrollMaxH == 0 ? component->width : component->scrollMaxH;
    int scrollH = component->scrollMaxV == 0 ? component->height : component->scrollMaxV;
    layoutComponents(component->id, forceResize, scrollW, scrollH, components[component->id >> 16]);
    if (component->createdComponents != nullptr) {
        layoutComponents(component->id, forceResize, scrollW, scrollH, component->createdComponents);
    }
    jvm::Ref<ComponentPointer> ptr = jvm::jcast<ComponentPointer>(openInterfaces->get((int64_t)component->id));
    if (ptr != nullptr) {
        layoutInterface(scrollH, forceResize, ptr->interfaceId, scrollW);
    }
}

void InterfaceList::layoutComponents(int overlayerId, bool forceResize, int width, int height, jvm::JArray<jvm::Ref<Component> > children) {
    for (int i = 0; i < children.length(); i++) {
        jvm::Ref<Component> child = children[i];
        if (child != nullptr && child->overlayer == overlayerId) {
            calculateSize(height, width, child, forceResize);
            calculatePosition(child, height, width);
            if (child->scrollMaxH - child->width < child->scrollX) {
                child->scrollX = child->scrollMaxH - child->width;
            }
            if (child->scrollY > child->scrollMaxV - child->height) {
                child->scrollY = child->scrollMaxV - child->height;
            }
            if (child->scrollY < 0) {
                child->scrollY = 0;
            }
            if (child->scrollX < 0) {
                child->scrollX = 0;
            }
            if (child->type == 0) {
                layoutComponent(child, forceResize);
            }
        }
    }
}

void InterfaceList::runOnLoadScripts(int interfaceId) {
    if ((interfaceId == -1) || !load(interfaceId)) {
        return;
    }
    jvm::JArray<jvm::Ref<Component> > children = components[interfaceId];
    for (int i = 0; i < children.length(); i++) {
        jvm::Ref<Component> child = children[i];
        if (child->onLoad != nullptr) {
            jvm::Ref<HookRequest> hookRequest = jvm::jnew<HookRequest>();
            hookRequest->arguments = child->onLoad;
            hookRequest->source = child;
            ScriptRunner::run(2000000, hookRequest);
        }
    }
}

void InterfaceList::closeInterface(bool shouldUnload, jvm::Ref<ComponentPointer> pointer) {
    int componentId = (int)pointer->key;
    int interfaceId = pointer->interfaceId;
    pointer->unlink();
    if (shouldUnload) {
        unload(interfaceId);
    }
    removeProperties(interfaceId);
    jvm::Ref<Component> component = getComponent(componentId);
    if (component != nullptr) {
        redraw(component);
    }
    int menuSize = MiniMenu::size;
    int maxWidth = 0;
    for (maxWidth = 0; maxWidth < menuSize; maxWidth++) {
        if (isInterfaceAction(MiniMenu::actions[maxWidth])) {
            MiniMenu::remove(maxWidth);
        }
    }
    if (MiniMenu::size == 1) {
        Cs1ScriptRunner::isMenuOpen = false;
        redrawScreen(menuX, menuWidth, menuY, menuHeight);
    } else {
        redrawScreen(menuX, menuWidth, menuY, menuHeight);
        maxWidth = Fonts::b12Full->getStringWidth(LocalizedText::CHOOSE_OPTION);
        for (int i = 0; i < MiniMenu::size; i++) {
            int opWidth = Fonts::b12Full->getStringWidth(MiniMenu::getOp(i));
            if (maxWidth < opWidth) {
                maxWidth = opWidth;
            }
        }
        menuHeight = MiniMenu::size * 15 + (useStyledMenu ? 26 : 22);
        menuWidth = maxWidth + 8;
    }
    if (topLevelInterface != -1) {
        runScripts(1, topLevelInterface);
    }
}

void InterfaceList::calculatePosition(jvm::Ref<Component> component, int parentH, int parentW) {
    if (component->xMode == 0) {
        component->y = component->baseY;
    } else if (component->xMode == 1) {
        component->y = (parentH - component->height) / 2 + component->baseY;
    } else if (component->xMode == 2) {
        component->y = parentH - component->height - component->baseY;
    } else if (component->xMode == 3) {
        component->y = (component->baseY * parentH) >> 14;
    } else if (component->xMode == 4) {
        component->y = ((parentH * component->baseY) >> 14) + (parentH - component->height) / 2;
    } else {
        component->y = parentH - ((parentH * component->baseY) >> 14) - component->height;
    }
    if (component->yMode == 0) {
        component->x = component->baseX;
    } else if (component->yMode == 1) {
        component->x = component->baseX + (parentW - component->width) / 2;
    } else if (component->yMode == 2) {
        component->x = parentW - component->baseX - component->width;
    } else if (component->yMode == 3) {
        component->x = (component->baseX * parentW) >> 14;
    } else if (component->yMode == 4) {
        component->x = ((component->baseX * parentW) >> 14) + (parentW - component->width) / 2;
    } else {
        component->x = parentW - ((parentW * component->baseX) >> 14) - component->width;
    }
    if (!Cheat::qaOpTest || (getServerActiveProperties(component)->events == 0 && component->type != 0)) {
        return;
    }
    if (component->y < 0) {
        component->y = 0;
    } else if (component->height + component->y > parentH) {
        component->y = parentH - component->height;
    }
    if (component->x < 0) {
        component->x = 0;
    } else if (parentW < component->x + component->width) {
        component->x = parentW - component->width;
    }
}

void InterfaceList::update(jvm::Ref<Component> component) {
    jvm::Ref<Component> parent = getParent(component);
    int parentW = 0;
    int parentH = 0;
    if (parent == nullptr) {
        parentH = GameShell::canvasHeight;
        parentW = GameShell::canvasWidth;
    } else {
        parentH = parent->height;
        parentW = parent->width;
    }
    calculateSize(parentH, parentW, component, false);
    calculatePosition(component, parentH, parentW);
}

void InterfaceList::calculateSize(int parentH, int parentW, jvm::Ref<Component> component, bool triggerResize) {
    int oldW = component->width;
    int oldH = component->height;
    if (component->dynamicWidthValue == 0) {
        component->width = component->baseWidth;
    } else if (component->dynamicWidthValue == 1) {
        component->width = parentW - component->baseWidth;
    } else if (component->dynamicWidthValue == 2) {
        component->width = (component->baseWidth * parentW) >> 14;
    } else if (component->dynamicWidthValue == 3) {
        if (component->type == 2) {
            component->width = component->baseWidth * 32 + (component->baseWidth - 1) * component->invMarginX;
        } else if (component->type == 7) {
            component->width = component->baseWidth * 115 + component->invMarginX * (component->baseWidth - 1);
        }
    }
    if (component->dynamicHeightValue == 0) {
        component->height = component->baseHeight;
    } else if (component->dynamicHeightValue == 1) {
        component->height = parentH - component->baseHeight;
    } else if (component->dynamicHeightValue == 2) {
        component->height = (parentH * component->baseHeight) >> 14;
    } else if (component->dynamicHeightValue == 3) {
        if (component->type == 2) {
            component->height = (component->baseHeight - 1) * component->invMarginY + component->baseHeight * 32;
        } else if (component->type == 7) {
            component->height = component->baseHeight * 12 + (component->baseHeight - 1) * component->invMarginY;
        }
    }
    if (component->dynamicWidthValue == 4) {
        component->width = jvm::idiv(component->aspectWidth * component->height, component->aspectHeight);
    }
    if (component->dynamicHeightValue == 4) {
        component->height = jvm::idiv(component->aspectHeight * component->width, component->aspectWidth);
    }
    if (Cheat::qaOpTest && ((getServerActiveProperties(component)->events != 0) || (component->type == 0))) {
        if (component->height < 5 && component->width < 5) {
            component->height = 5;
            component->width = 5;
        } else {
            if (component->width <= 0) {
                component->width = 5;
            }
            if (component->height <= 0) {
                component->height = 5;
            }
        }
    }
    if (component->clientCode == 1337) {
        gameViewportComponent = component;
    }
    if (triggerResize && component->onResize != nullptr && ((oldW != component->width) || (component->height != oldH))) {
        jvm::Ref<HookRequest> hookRequest = jvm::jnew<HookRequest>();
        hookRequest->arguments = component->onResize;
        hookRequest->source = component;
        lowPriorityRequests->addTail(hookRequest);
    }
}

jvm::Ref<Component> InterfaceList::getParent(jvm::Ref<Component> component) {
    if (component->overlayer != -1) {
        return getComponent(component->overlayer);
    }
    int interfaceId = jvm::iushr(component->id, 16);
    jvm::Ref<HashTableIterator> iter = jvm::jnew<HashTableIterator>(openInterfaces);
    for (jvm::Ref<ComponentPointer> ptr = jvm::jcast<ComponentPointer>(iter->first()); ptr != nullptr; ptr = jvm::jcast<ComponentPointer>(iter->next())) {
        if (interfaceId == ptr->interfaceId) {
            return getComponent((int)ptr->key);
        }
    }
    return nullptr;
}

void InterfaceList::redrawScreen(int x, int w, int y, int h) {
    for (int i = 0; i < rectangles; i++) {
        if (rectangleWidth[i] + rectangleX[i] > x && w + x > rectangleX[i] && y < rectangleHeight[i] + rectangleY[i] && InterfaceList::rectangleY[i] < y + h) {
            rectangleDirty[i] = true;
        }
    }
}

void InterfaceList::removeProperties(int interfaceId) {
    for (jvm::Ref<Node> node = properties->head(); node != nullptr; node = properties->next()) {
        if (((node->key >> 48) & INT64_C(65535)) == (int64_t)interfaceId) {
            node->unlink();
        }
    }
}

void InterfaceList::runScripts(int scriptId, int interfaceId) {
    if (load(interfaceId)) {
        runScriptsRecursive(components[interfaceId], scriptId);
    }
}

void InterfaceList::runScriptsRecursive(jvm::JArray<jvm::Ref<Component> > children, int scriptId) {
    for (int i = 0; i < children.length(); i++) {
        jvm::Ref<Component> child = children[i];
        if (child != nullptr) {
            if (child->type == 0) {
                if (child->createdComponents != nullptr) {
                    runScriptsRecursive(child->createdComponents, scriptId);
                }
                jvm::Ref<ComponentPointer> ptr = jvm::jcast<ComponentPointer>(openInterfaces->get((int64_t)child->id));
                if (ptr != nullptr) {
                    runScripts(scriptId, ptr->interfaceId);
                }
            }
            jvm::Ref<HookRequest> hookRequest;
            if (scriptId == 0 && child->onDialogAbort != nullptr) {
                hookRequest = jvm::jnew<HookRequest>();
                hookRequest->arguments = child->onDialogAbort;
                hookRequest->source = child;
                ScriptRunner::run(hookRequest);
            }
            if (scriptId == 1 && child->onWidgetsOpenClose != nullptr) {
                if (child->createdComponentId >= 0) {
                    jvm::Ref<Component> parent = getComponent(child->id);
                    if ((parent == nullptr) || (parent->createdComponents == nullptr) || (child->createdComponentId >= parent->createdComponents.length()) || (parent->createdComponents[child->createdComponentId] != child)) {
                        continue;
                    }
                }
                hookRequest = jvm::jnew<HookRequest>();
                hookRequest->arguments = child->onWidgetsOpenClose;
                hookRequest->source = child;
                ScriptRunner::run(hookRequest);
            }
        }
    }
}

void InterfaceList::processSubInterface(int scrollY, int y, int scrollX, int h, int interfaceId, int x, int w) {
    if (load(interfaceId)) {
        processComponents(components[interfaceId], -1, x, y, h, w, scrollY, scrollX);
    }
}

void InterfaceList::processComponents(jvm::JArray<jvm::Ref<Component> > children, int overlayerId, int clipLeft, int clipTop, int clipRight, int clipBottom, int parentX, int parentY) {
    for (int i = 0; i < children.length(); i++) {
        jvm::Ref<Component> component = children[i];
        if (component != nullptr && component->overlayer == overlayerId && (!component->if3 || (component->type == 0) || component->hasEventHandlers || (getServerActiveProperties(component)->events != 0) || (component == Cs1ScriptRunner::dragParentComponent) || (component->clientCode == 1338)) && (!component->if3 || !isHidden(component))) {
            int absX = component->x + parentX;
            int absY = component->y + parentY;
            int left = 0;
            int top = 0;
            int right = 0;
            int bottom = 0;
            if (component->type == 2) {
                left = clipLeft;
                top = clipTop;
                right = clipRight;
                bottom = clipBottom;
            } else {
                int compRight = absX + component->width;
                int compBottom = absY + component->height;
                if (component->type == 9) {
                    compRight++;
                    compBottom++;
                }
                left = absX > clipLeft ? absX : clipLeft;
                top = absY > clipTop ? absY : clipTop;
                right = compRight < clipRight ? compRight : clipRight;
                bottom = compBottom < clipBottom ? compBottom : clipBottom;
            }
            if (component == Cs1ScriptRunner::draggedComponent) {
                dragSourceFound = true;
                dragSourceX = absX;
                dragSourceY = absY;
            }
            if (!component->if3 || (left < right && top < bottom)) {
                if (component->type == 0) {
                    if (!component->if3 && InterfaceList::isHidden(component) && InterfaceList::hoveredComponent != component) {
                        continue;
                    }
                    if (component->noClickThrough && Mouse::lastMouseX >= left && Mouse::lastMouseY >= top && Mouse::lastMouseX < right && Mouse::lastMouseY < bottom) {
                        for (jvm::Ref<HookRequest> req = jvm::jcast<HookRequest>(lowPriorityRequests->head()); req != nullptr; req = jvm::jcast<HookRequest>(lowPriorityRequests->next())) {
                            if (req->cancelOnMouseExit) {
                                req->unlink();
                                req->source->mouseOver = false;
                            }
                        }
                        if (Cs1ScriptRunner::dragElapsedTicks == 0) {
                            Cs1ScriptRunner::draggedComponent = nullptr;
                            Cs1ScriptRunner::dragParentComponent = nullptr;
                        }
                        worldMapDragState = 0;
                    }
                }
                if (component->if3) {
                    bool isHovered = false;
                    isHovered = Mouse::lastMouseX >= left && Mouse::lastMouseY >= top && Mouse::lastMouseX < right && Mouse::lastMouseY < bottom;
                    bool isPressed = Mouse::pressedButton == 1 && isHovered;
                    bool isClicked = Mouse::clickButton == 1 && Mouse::clickX >= left && Mouse::clickY >= top && Mouse::clickX < right && Mouse::clickY < bottom;
                    int j = 0;
                    int k = 0;
                    if (component->keyCodes != nullptr) {
                        for (j = 0; j < component->keyCodes.length(); j++) {
                            if (Keyboard::pressedKeys[component->keyCodes[j]]) {
                                if ((component->keyRepeatTimers == nullptr) || (client::loop >= component->keyRepeatTimers[j])) {
                                    int8_t modifier = component->keyModifiers[j];
                                    if ((modifier == 0) || ((((modifier & 0x2) == 0) || Keyboard::pressedKeys[Keyboard::KEY_ALT]) && (((modifier & 0x1) == 0) || Keyboard::pressedKeys[Keyboard::KEY_CTRL]) && (((modifier & 0x4) == 0) || Keyboard::pressedKeys[Keyboard::KEY_SHIFT]))) {
                                        ClientProt::sendButtonClick(JagString::EMPTY, -1, j + 1, component->id);
                                        k = component->keyRepeatDelays[j];
                                        if (component->keyRepeatTimers == nullptr) {
                                            component->keyRepeatTimers = jvm::JArray<int>(component->keyCodes.length());
                                        }
                                        if (k == 0) {
                                            component->keyRepeatTimers[j] = 2147483647;
                                        } else {
                                            component->keyRepeatTimers[j] = client::loop + k;
                                        }
                                    }
                                }
                            } else if (component->keyRepeatTimers != nullptr) {
                                component->keyRepeatTimers[j] = 0;
                            }
                        }
                    }
                    if (isClicked) {
                        Cs1ScriptRunner::startComponentDrag(Mouse::clickY - absY, Mouse::clickX - absX, component);
                    }
                    if (Cs1ScriptRunner::draggedComponent != nullptr && Cs1ScriptRunner::draggedComponent != component && isHovered && InterfaceList::getServerActiveProperties(component)->isDragTarget()) {
                        dragTargetComponent = component;
                    }
                    if (component == Cs1ScriptRunner::dragParentComponent) {
                        dragParentFound = true;
                        Cs1ScriptRunner::dragBoundsMinX = absX;
                        dragParentY = absY;
                    }
                    if (component->hasEventHandlers || (component->clientCode != 0)) {
                        jvm::Ref<HookRequest> request;
                        if (isHovered && MouseWheel::wheelRotation != 0 && component->onScroll != nullptr) {
                            request = jvm::jnew<HookRequest>();
                            request->cancelOnMouseExit = true;
                            request->source = component;
                            request->mouseY = MouseWheel::wheelRotation;
                            request->arguments = component->onScroll;
                            lowPriorityRequests->addTail(request);
                        }
                        if ((Cs1ScriptRunner::draggedComponent != nullptr) || (clickedInventoryComponent != nullptr) || Cs1ScriptRunner::isMenuOpen || (component->clientCode != 1400 && InterfaceList::worldMapDragState > 0)) {
                            isClicked = false;
                            isPressed = false;
                            isHovered = false;
                        }
                        int skill = 0;
                        if (component->clientCode != 0) {
                            if (component->clientCode == 1337) {
                                gameViewportComponent = component;
                                redraw(component);
                                continue;
                            }
                            if (component->clientCode == 1338) {
                                if (isClicked) {
                                    clickOffsetX = Mouse::clickX - absX;
                                    MiniMenu::clickOffsetY = Mouse::clickY - absY;
                                }
                                continue;
                            }
                            if (component->clientCode == 1400) {
                                WorldMap::component = component;
                                if (isClicked) {
                                    if (Keyboard::pressedKeys[Keyboard::KEY_CTRL] && LoginManager::staffModLevel > 0) {
                                        j = jvm::d2i(((double)(Mouse::clickX - absX - component->width / 2) * 2.0 / (double)WorldMap::zoom));
                                        skill = jvm::d2i(((double)(Mouse::clickY - absY - component->height / 2) * 2.0 / (double)WorldMap::zoom));
                                        k = WorldMap::viewX + j;
                                        int mapY = WorldMap::viewY + skill;
                                        int tileX = k + WorldMap::originX;
                                        int tileY = WorldMap::length + WorldMap::originY - mapY - 1;
                                        Cheat::teleport(tileX, tileY, 0);
                                        ClientProt::closeWidget();
                                        continue;
                                    }
                                    worldMapDragState = 1;
                                    Cs1ScriptRunner::dragStartMouseX = Mouse::lastMouseX;
                                    Cs1ScriptRunner::dragStartMouseY = Mouse::lastMouseY;
                                    continue;
                                }
                                if (isPressed && InterfaceList::worldMapDragState > 0) {
                                    if (worldMapDragState == 1 && ((Cs1ScriptRunner::dragStartMouseX != Mouse::lastMouseX) || (Cs1ScriptRunner::dragStartMouseY != Mouse::lastMouseY))) {
                                        worldMapDragStartX = WorldMap::viewX;
                                        worldMapDragStartY = WorldMap::viewY;
                                        worldMapDragState = 2;
                                    }
                                    if (worldMapDragState == 2) {
                                        WorldMap::setViewX(worldMapDragStartX + jvm::d2i(((double)(Cs1ScriptRunner::dragStartMouseX - Mouse::lastMouseX) * 2.0 / (double)WorldMap::targetZoom)));
                                        WorldMap::setViewY(worldMapDragStartY + jvm::d2i(((double)(Cs1ScriptRunner::dragStartMouseY - Mouse::lastMouseY) * 2.0 / (double)WorldMap::targetZoom)));
                                    }
                                    continue;
                                }
                                worldMapDragState = 0;
                                continue;
                            }
                            if (component->clientCode == 1401) {
                                if (isPressed) {
                                    WorldMap::setViewFromMousePosition(component->width, Mouse::lastMouseY - absY, Mouse::lastMouseX - absX, component->height);
                                }
                                continue;
                            }
                            if (component->clientCode == 1402) {
                                if (!GlRenderer::enabled) {
                                    redraw(component);
                                }
                                continue;
                            }
                        }
                        if (!component->dragging && isClicked) {
                            component->dragging = true;
                            if (component->onClickRepeat != nullptr) {
                                request = jvm::jnew<HookRequest>();
                                request->cancelOnMouseExit = true;
                                request->source = component;
                                request->mouseX = Mouse::clickX - absX;
                                request->mouseY = Mouse::clickY - absY;
                                request->arguments = component->onClickRepeat;
                                lowPriorityRequests->addTail(request);
                            }
                        }
                        if (component->dragging && isPressed && component->onDrag != nullptr) {
                            request = jvm::jnew<HookRequest>();
                            request->cancelOnMouseExit = true;
                            request->source = component;
                            request->mouseX = Mouse::lastMouseX - absX;
                            request->mouseY = Mouse::lastMouseY - absY;
                            request->arguments = component->onDrag;
                            lowPriorityRequests->addTail(request);
                        }
                        if (component->dragging && !isPressed) {
                            component->dragging = false;
                            if (component->onRelease != nullptr) {
                                request = jvm::jnew<HookRequest>();
                                request->cancelOnMouseExit = true;
                                request->source = component;
                                request->mouseX = Mouse::lastMouseX - absX;
                                request->mouseY = Mouse::lastMouseY - absY;
                                request->arguments = component->onRelease;
                                mediumPriorityRequests->addTail(request);
                            }
                        }
                        if (isPressed && component->onHold != nullptr) {
                            request = jvm::jnew<HookRequest>();
                            request->cancelOnMouseExit = true;
                            request->source = component;
                            request->mouseX = Mouse::lastMouseX - absX;
                            request->mouseY = Mouse::lastMouseY - absY;
                            request->arguments = component->onHold;
                            lowPriorityRequests->addTail(request);
                        }
                        if (!component->mouseOver && isHovered) {
                            component->mouseOver = true;
                            if (component->onMouseOver != nullptr) {
                                request = jvm::jnew<HookRequest>();
                                request->cancelOnMouseExit = true;
                                request->source = component;
                                request->mouseX = Mouse::lastMouseX - absX;
                                request->mouseY = Mouse::lastMouseY - absY;
                                request->arguments = component->onMouseOver;
                                lowPriorityRequests->addTail(request);
                            }
                        }
                        if (component->mouseOver && isHovered && component->onMouseRepeat != nullptr) {
                            request = jvm::jnew<HookRequest>();
                            request->cancelOnMouseExit = true;
                            request->source = component;
                            request->mouseX = Mouse::lastMouseX - absX;
                            request->mouseY = Mouse::lastMouseY - absY;
                            request->arguments = component->onMouseRepeat;
                            lowPriorityRequests->addTail(request);
                        }
                        if (component->mouseOver && !isHovered) {
                            component->mouseOver = false;
                            if (component->onMouseLeave != nullptr) {
                                request = jvm::jnew<HookRequest>();
                                request->cancelOnMouseExit = true;
                                request->source = component;
                                request->mouseX = Mouse::lastMouseX - absX;
                                request->mouseY = Mouse::lastMouseY - absY;
                                request->arguments = component->onMouseLeave;
                                mediumPriorityRequests->addTail(request);
                            }
                        }
                        if (component->onTimer != nullptr) {
                            request = jvm::jnew<HookRequest>();
                            request->source = component;
                            request->arguments = component->onTimer;
                            highPriorityRequests->addTail(request);
                        }
                        jvm::Ref<HookRequest> request2;
                        if (component->onVarcTransmit != nullptr && VarcDomain::updatedVarcsWriterIndex > component->updatedVarcsReaderIndex) {
                            if ((component->varcTriggers == nullptr) || (VarcDomain::updatedVarcsWriterIndex - component->updatedVarcsReaderIndex > 32)) {
                                request = jvm::jnew<HookRequest>();
                                request->source = component;
                                request->arguments = component->onVarcTransmit;
                                lowPriorityRequests->addTail(request);
                            } else {
                                for (j = component->updatedVarcsReaderIndex; j < VarcDomain::updatedVarcsWriterIndex; j++) {
                                    skill = VarcDomain::updatedVarcs[j & 0x1F];
                                    for (k = 0; k < component->varcTriggers.length(); k++) {
                                        if (component->varcTriggers[k] == skill) {
                                            request2 = jvm::jnew<HookRequest>();
                                            request2->source = component;
                                            request2->arguments = component->onVarcTransmit;
                                            lowPriorityRequests->addTail(request2);
                                            goto checkVarcs_break1;
                                        }
                                    }
                                }
                                checkVarcs_break1:;
                            }
                            component->updatedVarcsReaderIndex = VarcDomain::updatedVarcsWriterIndex;
                        }
                        if (component->onVarcstrTransmit != nullptr && VarcDomain::updatedVarcstrsWriterIndex > component->updatedVarcstrsReaderIndex) {
                            if ((component->varcstrTriggers == nullptr) || (VarcDomain::updatedVarcstrsWriterIndex - component->updatedVarcstrsReaderIndex > 32)) {
                                request = jvm::jnew<HookRequest>();
                                request->source = component;
                                request->arguments = component->onVarcstrTransmit;
                                lowPriorityRequests->addTail(request);
                            } else {
                                for (j = component->updatedVarcstrsReaderIndex; j < VarcDomain::updatedVarcstrsWriterIndex; j++) {
                                    skill = VarcDomain::updatedVarcstrs[j & 0x1F];
                                    for (k = 0; k < component->varcstrTriggers.length(); k++) {
                                        if (component->varcstrTriggers[k] == skill) {
                                            request2 = jvm::jnew<HookRequest>();
                                            request2->source = component;
                                            request2->arguments = component->onVarcstrTransmit;
                                            lowPriorityRequests->addTail(request2);
                                            goto checkVarcstrs_break2;
                                        }
                                    }
                                }
                                checkVarcstrs_break2:;
                            }
                            component->updatedVarcstrsReaderIndex = VarcDomain::updatedVarcstrsWriterIndex;
                        }
                        if (component->onVarpTransmit != nullptr && VarpDomain::updatedVarpsWriterIndex > component->updatedVarpsReaderIndex) {
                            if ((component->varpTriggers == nullptr) || (VarpDomain::updatedVarpsWriterIndex - component->updatedVarpsReaderIndex > 32)) {
                                request = jvm::jnew<HookRequest>();
                                request->source = component;
                                request->arguments = component->onVarpTransmit;
                                lowPriorityRequests->addTail(request);
                            } else {
                                for (j = component->updatedVarpsReaderIndex; j < VarpDomain::updatedVarpsWriterIndex; j++) {
                                    skill = VarpDomain::updatedVarps[j & 0x1F];
                                    for (k = 0; k < component->varpTriggers.length(); k++) {
                                        if (component->varpTriggers[k] == skill) {
                                            request2 = jvm::jnew<HookRequest>();
                                            request2->source = component;
                                            request2->arguments = component->onVarpTransmit;
                                            lowPriorityRequests->addTail(request2);
                                            goto checkVarps_break3;
                                        }
                                    }
                                }
                                checkVarps_break3:;
                            }
                            component->updatedVarpsReaderIndex = VarpDomain::updatedVarpsWriterIndex;
                        }
                        if (component->onInvTransmit != nullptr && Inv::updatedInventoriesWriterIndex > component->updatedInventoriesReaderIndex) {
                            if ((component->inventoryTriggers == nullptr) || (Inv::updatedInventoriesWriterIndex - component->updatedInventoriesReaderIndex > 32)) {
                                request = jvm::jnew<HookRequest>();
                                request->source = component;
                                request->arguments = component->onInvTransmit;
                                lowPriorityRequests->addTail(request);
                            } else {
                                for (j = component->updatedInventoriesReaderIndex; j < Inv::updatedInventoriesWriterIndex; j++) {
                                    skill = Inv::updatedInventories[j & 0x1F];
                                    for (k = 0; k < component->inventoryTriggers.length(); k++) {
                                        if (component->inventoryTriggers[k] == skill) {
                                            request2 = jvm::jnew<HookRequest>();
                                            request2->source = component;
                                            request2->arguments = component->onInvTransmit;
                                            lowPriorityRequests->addTail(request2);
                                            goto outer_break4;
                                        }
                                    }
                                }
                                outer_break4:;
                            }
                            component->updatedInventoriesReaderIndex = Inv::updatedInventoriesWriterIndex;
                        }
                        if (component->onStatTransmit != nullptr && PlayerSkillXpTable::updatedStatsWriterIndex > component->updatedStatsReaderIndex) {
                            if ((component->statTriggers == nullptr) || (PlayerSkillXpTable::updatedStatsWriterIndex - component->updatedStatsReaderIndex > 32)) {
                                request = jvm::jnew<HookRequest>();
                                request->source = component;
                                request->arguments = component->onStatTransmit;
                                lowPriorityRequests->addTail(request);
                            } else {
                                for (j = component->updatedStatsReaderIndex; j < PlayerSkillXpTable::updatedStatsWriterIndex; j++) {
                                    skill = PlayerSkillXpTable::updatedStats[j & 0x1F];
                                    for (k = 0; k < component->statTriggers.length(); k++) {
                                        if (component->statTriggers[k] == skill) {
                                            request2 = jvm::jnew<HookRequest>();
                                            request2->source = component;
                                            request2->arguments = component->onStatTransmit;
                                            lowPriorityRequests->addTail(request2);
                                            goto outer_break5;
                                        }
                                    }
                                }
                                outer_break5:;
                            }
                            component->updatedStatsReaderIndex = PlayerSkillXpTable::updatedStatsWriterIndex;
                        }
                        if (Chat::transmitAt > component->lastTransmitTimer && component->onMsg != nullptr) {
                            request = jvm::jnew<HookRequest>();
                            request->source = component;
                            request->arguments = component->onMsg;
                            lowPriorityRequests->addTail(request);
                        }
                        if (FriendsList::transmitAt > component->lastTransmitTimer && component->onFriendTransmit != nullptr) {
                            request = jvm::jnew<HookRequest>();
                            request->source = component;
                            request->arguments = component->onFriendTransmit;
                            lowPriorityRequests->addTail(request);
                        }
                        if (ClanChat::transmitAt > component->lastTransmitTimer && component->onClanTransmit != nullptr) {
                            request = jvm::jnew<HookRequest>();
                            request->source = component;
                            request->arguments = component->onClanTransmit;
                            lowPriorityRequests->addTail(request);
                        }
                        if (StockMarketManager::transmitAt > component->lastTransmitTimer && component->onStockTransmit != nullptr) {
                            request = jvm::jnew<HookRequest>();
                            request->source = component;
                            request->arguments = component->onStockTransmit;
                            lowPriorityRequests->addTail(request);
                        }
                        if (miscTransmitAt > component->lastTransmitTimer && component->onMiscTransmit != nullptr) {
                            request = jvm::jnew<HookRequest>();
                            request->source = component;
                            request->arguments = component->onMiscTransmit;
                            lowPriorityRequests->addTail(request);
                        }
                        component->lastTransmitTimer = transmitTimer;
                        if (component->onKey != nullptr) {
                            for (j = 0; j < keyQueueSize; j++) {
                                jvm::Ref<HookRequest> keyRequest = jvm::jnew<HookRequest>();
                                keyRequest->source = component;
                                keyRequest->keyCode = keyCodes[j];
                                keyRequest->keyChar = keyChars[j];
                                keyRequest->arguments = component->onKey;
                                lowPriorityRequests->addTail(keyRequest);
                            }
                        }
                        if (Camera::splineJustFinished && component->onMinimapUnlock != nullptr) {
                            request = jvm::jnew<HookRequest>();
                            request->source = component;
                            request->arguments = component->onMinimapUnlock;
                            lowPriorityRequests->addTail(request);
                        }
                    }
                }
                if (!component->if3 && Cs1ScriptRunner::draggedComponent == nullptr && InterfaceList::clickedInventoryComponent == nullptr && !Cs1ScriptRunner::isMenuOpen) {
                    if (((component->hoverOverlayer >= 0) || (component->overColor != 0)) && Mouse::lastMouseX >= left && Mouse::lastMouseY >= top && Mouse::lastMouseX < right && Mouse::lastMouseY < bottom) {
                        if (component->hoverOverlayer >= 0) {
                            hoveredComponent = children[component->hoverOverlayer];
                        } else {
                            hoveredComponent = component;
                        }
                    }
                    if (component->type == 8 && Mouse::lastMouseX >= left && Mouse::lastMouseY >= top && Mouse::lastMouseX < right && Mouse::lastMouseY < bottom) {
                        Protocol::tooltipComponent = component;
                    }
                    if (component->scrollMaxV > component->height) {
                        handleScrollbar(Mouse::lastMouseY, component->height, component, Mouse::lastMouseX, absX + component->width, absY, component->scrollMaxV);
                    }
                }
                if (component->type == 0) {
                    processComponents(children, component->id, left, top, right, bottom, absX - component->scrollX, absY - component->scrollY);
                    if (component->createdComponents != nullptr) {
                        processComponents(component->createdComponents, component->id, left, top, right, bottom, absX - component->scrollX, absY - component->scrollY);
                    }
                    jvm::Ref<ComponentPointer> subPtr = jvm::jcast<ComponentPointer>(openInterfaces->get((int64_t)component->id));
                    if (subPtr != nullptr) {
                        processSubInterface(absX, top, absY, right, subPtr->interfaceId, left, bottom);
                    }
                }
            }
        }
    }
}

bool InterfaceList::isInterfaceAction(int16_t actionCode) {
    if ((actionCode == 47) || (actionCode == 5) || (actionCode == 43) || (actionCode == 35) || (actionCode == 58) || (actionCode == 22) || (actionCode == 40) || (actionCode == 3)) {
        return true;
    } else if ((actionCode == 9) || (actionCode == 12) || (actionCode == 1006) || (actionCode == 1003)) {
        return true;
    } else if ((actionCode == 25) || (actionCode == 23) || (actionCode == 48) || (actionCode == 7) || (actionCode == 13)) {
        return true;
    } else {
        return (actionCode == 8) || (actionCode == 32) || (actionCode == 28) || (actionCode == 59) || (actionCode == 51) || (actionCode == 41);
    }
}

void InterfaceList::resetToLoginScreen(bool fullReset) {
    if (fullReset) {
        if (topLevelInterface != -1) {
            unload(topLevelInterface);
        }
        for (jvm::Ref<ComponentPointer> ptr = jvm::jcast<ComponentPointer>(openInterfaces->head()); ptr != nullptr; ptr = jvm::jcast<ComponentPointer>(openInterfaces->next())) {
            closeInterface(true, ptr);
        }
        topLevelInterface = -1;
        openInterfaces = jvm::jnew<HashTable>(8);
        InterfaceList::reset();
        topLevelInterface = LoginManager::loginScreenId;
        layoutTopLevel(false);
        ScriptRunner::forceRedrawAllRectangles();
        runOnLoadScripts(topLevelInterface);
    }
    MiniMenu::defaultCursorId = -1;
    setCursor(ScriptRunner::scriptCursorId);
    PlayerList::self = jvm::jnew<Player>();
    PlayerList::self->yFine = 3000;
    PlayerList::self->xFine = 3000;
    if (!GlRenderer::enabled) {
        Flames::load(client::js5Archive8);
        client::setGameState(10);
        return;
    }
    if (Camera::cameraType == 2) {
        Camera::renderX = Camera::lockedTargetX << 7;
        Camera::renderY = Camera::lockedTargetY << 7;
    } else {
        Camera::updateLoginScreenCamera();
    }
    FogManager::setInstantFade();
    LoginManager::setupLoadingScreenRegion();
    client::setGameState(28);
}

void InterfaceList::forceRedrawScreen(int x, int y, int h, int w) {
    for (int i = 0; i < rectangles; i++) {
        if (x < rectangleX[i] + rectangleWidth[i] && x + w > rectangleX[i] && InterfaceList::rectangleY[i] + rectangleHeight[i] > y && InterfaceList::rectangleY[i] < h + y) {
            rectangleRedraw[i] = true;
        }
    }
}

void InterfaceList::updateLoginScreen() {
    if (topLevelInterface != -1) {
        updateAnimations(topLevelInterface);
    }
    for (int i = 0; i < rectangles; i++) {
        if (rectangleDirty[i]) {
            rectangleRedraw[i] = true;
        }
        rectangleDirtySnapshot[i] = rectangleDirty[i];
        rectangleDirty[i] = false;
    }
    Cs1ScriptRunner::gameSceneTooltipX = -1;
    mouseOverInventoryInterface = nullptr;
    currentRenderLoop = client::loop;
    if (GlRenderer::enabled) {
        ScriptRunner::glSceneNeedsRender = true;
    }
    viewportX = -1;
    if (topLevelInterface != -1) {
        rectangles = 0;
        Cs1ScriptRunner::renderTopLevelInterface();
    }
    if (GlRenderer::enabled) {
        GlRaster::resetClipRegion();
    } else {
        SoftwareRaster::resetClip();
    }
    PadFocus::draw();  // not in Java
    Protocol::sceneDelta = 0;
}

jvm::Ref<Component> InterfaceList::getDragRenderParent(jvm::Ref<Component> component) {
    int depth = getServerActiveProperties(component)->getDragDepth();
    if (depth == 0) {
        return nullptr;
    }
    for (int i = 0; i < depth; i++) {
        component = getComponent(component->overlayer);
        if (component == nullptr) {
            return nullptr;
        }
    }
    return component;
}

bool InterfaceList::isHidden(jvm::Ref<Component> component) {
    if (Cheat::qaOpTest) {
        if (getServerActiveProperties(component)->events != 0) {
            return false;
        }
        if (component->type == 0) {
            return false;
        }
    }
    return component->hidden;
}

void InterfaceList::handleScrollbar(int mouseY, int scrollbarH, jvm::Ref<Component> component, int mouseX, int barX, int barY, int scrollRange) {
    if (scrollbarDragging) {
        scrollbarDragMargin = 32;
    } else {
        scrollbarDragMargin = 0;
    }
    scrollbarDragging = false;
    int thumbSize = 0;
    if (Mouse::pressedButton != 0) {
        if (barX <= mouseX && barX + 16 > mouseX && mouseY >= barY && barY + 16 > mouseY) {
            component->scrollY -= 4;
            redraw(component);
        } else if (mouseX >= barX && mouseX < barX + 16 && mouseY >= scrollbarH + barY - 16 && scrollbarH + barY > mouseY) {
            component->scrollY += 4;
            redraw(component);
        } else if (mouseX >= barX - scrollbarDragMargin && mouseX < barX + scrollbarDragMargin + 16 && mouseY >= barY + 16 && scrollbarH + barY - 16 > mouseY) {
            thumbSize = jvm::idiv(scrollbarH * (scrollbarH - 32), scrollRange);
            if (thumbSize < 8) {
                thumbSize = 8;
            }
            int trackRange = scrollbarH - thumbSize - 32;
            int thumbPos = mouseY - thumbSize / 2 - barY - 16;
            component->scrollY = jvm::idiv((scrollRange - scrollbarH) * thumbPos, trackRange);
            redraw(component);
            scrollbarDragging = true;
        }
    }
    if (MouseWheel::wheelRotation == 0) {
        return;
    }
    thumbSize = component->width;
    if (barX - thumbSize <= mouseX && barY <= mouseY && mouseX < barX + 16 && scrollbarH + barY >= mouseY) {
        component->scrollY += MouseWheel::wheelRotation * 45;
        redraw(component);
    }
}

void InterfaceList::updateAnimations(int interfaceId) {
    if (load(interfaceId)) {
        updateAnimationsRecursive(-1, components[interfaceId]);
    }
}

void InterfaceList::updateAnimationsRecursive(int overlayerId, jvm::JArray<jvm::Ref<Component> > children) {
    for (int i = 0; i < children.length(); i++) {
        jvm::Ref<Component> child = children[i];
        if (child != nullptr && child->overlayer == overlayerId && (!child->if3 || !isHidden(child))) {
            if (child->type == 0) {
                if (!child->if3 && InterfaceList::isHidden(child) && child != hoveredComponent) {
                    continue;
                }
                updateAnimationsRecursive(child->id, children);
                if (child->createdComponents != nullptr) {
                    updateAnimationsRecursive(child->id, child->createdComponents);
                }
                jvm::Ref<ComponentPointer> ptr = jvm::jcast<ComponentPointer>(openInterfaces->get((int64_t)child->id));
                if (ptr != nullptr) {
                    updateAnimations(ptr->interfaceId);
                }
            }
            if (child->type == 6) {
                int seqId = 0;
                if ((child->modelSeqId != -1) || (child->activeModelSeqId != -1)) {
                    bool active = Cs1ScriptRunner::isTrue(child);
                    if (active) {
                        seqId = child->activeModelSeqId;
                    } else {
                        seqId = child->modelSeqId;
                    }
                    if (seqId != -1) {
                        jvm::Ref<SeqType> seq = SeqTypeList::get(seqId);
                        if (seq != nullptr) {
                            child->seqCycle += Protocol::sceneDelta;
                            while (child->seqCycle > seq->frameDelay[child->seqFrame]) {
                                child->seqCycle -= seq->frameDelay[child->seqFrame];
                                child->seqFrame++;
                                if (seq->frames.length() <= child->seqFrame) {
                                    child->seqFrame -= seq->replayoff;
                                    if ((child->seqFrame < 0) || (seq->frames.length() <= child->seqFrame)) {
                                        child->seqFrame = 0;
                                    }
                                }
                                child->seqNextFrame = child->seqFrame + 1;
                                if (seq->frames.length() <= child->seqNextFrame) {
                                    child->seqNextFrame -= seq->replayoff;
                                    if ((child->seqNextFrame < 0) || (seq->frames.length() <= child->seqNextFrame)) {
                                        child->seqNextFrame = -1;
                                    }
                                }
                                redraw(child);
                            }
                        }
                    }
                }
                if (child->modelRotationSpeed != 0 && !child->if3) {
                    int xSpeed = child->modelRotationSpeed >> 16;
                    int xDelta = xSpeed * Protocol::sceneDelta;
                    seqId = (child->modelRotationSpeed << 16) >> 16;
                    child->modelXAngle = (xDelta + child->modelXAngle) & 0x7FF;
                    seqId *= Protocol::sceneDelta;
                    child->modelYAngle = (child->modelYAngle + seqId) & 0x7FF;
                    redraw(child);
                }
            }
        }
    }
}

void InterfaceList::setCursor(int cursorId) {
    if (!Preferences::cursorsEnabled) {
        cursorId = -1;
    }
    if (cursorId == currentCursorId) {
        return;
    }
    if (cursorId != -1) {
        jvm::Ref<CursorType> cursorType = CursorTypeList::get(cursorId);
        jvm::Ref<SoftwareSprite> sprite = cursorType->getSprite();
        if (sprite == nullptr) {
            cursorId = -1;
        } else {
            [&]() -> jvm::Ref<PrivilegedRequest> { jvm::Ref<SignLink> seq1 = GameShell::signLink; jvm::JArray<int> seq2 = sprite->toFullImage(); return seq1->setCursor(seq2, sprite->innerWidth, GameShell::canvas, jvm::jnew<jext::java_awt_Point>(cursorType->hotSpotX, cursorType->hotSpotY), sprite->innerHeight); }();
            currentCursorId = cursorId;
        }
    }
    if (cursorId == -1 && InterfaceList::currentCursorId != -1) {
        GameShell::signLink->setCursor(nullptr, -1, GameShell::canvas, jvm::jnew<jext::java_awt_Point>(), -1);
        currentCursorId = -1;
    }
}

// static initializers, in Java's textual order
void InterfaceList::clinit() {
    lowPriorityRequests = jvm::jnew<LinkedList>();
    rectangleRedraw = jvm::JArray<bool>(100);
    keyChars = jvm::JArray<int>(128);
    keyCodes = jvm::JArray<int>(128);
    properties = jvm::jnew<HashTable>(512);
    rectangleX = jvm::JArray<int>(100);
    rectangleY = jvm::JArray<int>(100);
    rectangleWidth = jvm::JArray<int>(100);
    rectangleHeight = jvm::JArray<int>(100);
    rectangleDirty = jvm::JArray<bool>(100);
    HIDDEN_OPTION_PREFIX = JagString::parse(jvm::String("Hidden)2"));
    mediumPriorityRequests = jvm::jnew<LinkedList>();
    highPriorityRequests = jvm::jnew<LinkedList>();
    rectangleDirtySnapshot = jvm::JArray<bool>(100);
    openInterfaces = jvm::jnew<HashTable>(8);
}

} // namespace rt4
