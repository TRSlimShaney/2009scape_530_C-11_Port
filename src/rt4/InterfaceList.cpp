// rt4/InterfaceList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- InterfaceList ---------------------------------------------------------

jvm::Ref<LinkedList> InterfaceList::lowPriorityRequests;
jvm::JArray<jboolean> InterfaceList::rectangleRedraw;
jvm::JArray<jint> InterfaceList::keyChars;
jvm::JArray<jint> InterfaceList::keyCodes;
jvm::Ref<HashTable> InterfaceList::properties;
jvm::JArray<jint> InterfaceList::rectangleX;
jvm::JArray<jint> InterfaceList::rectangleY;
jvm::JArray<jint> InterfaceList::rectangleWidth;
jvm::JArray<jint> InterfaceList::rectangleHeight;
jvm::JArray<jboolean> InterfaceList::rectangleDirty;
jvm::Ref<JagString> InterfaceList::HIDDEN_OPTION_PREFIX;
jvm::Ref<LinkedList> InterfaceList::mediumPriorityRequests;
jvm::Ref<LinkedList> InterfaceList::highPriorityRequests;
jvm::JArray<jboolean> InterfaceList::rectangleDirtySnapshot;
jint InterfaceList::rectangles = 0;
jint InterfaceList::topLevelInterface = -1;
jvm::Ref<Js5> InterfaceList::spriteProvider;
jvm::Ref<Js5> InterfaceList::fontProvider;
jvm::Ref<Js5> InterfaceList::interfaceProvider;
jvm::Ref<Js5> InterfaceList::modelProvider;
jvm::JArray<jvm::JArray<jvm::Ref<Component> > > InterfaceList::components;
jvm::JArray<jboolean> InterfaceList::interfaceLoaded;
jint InterfaceList::keyQueueSize = 0;
jint InterfaceList::transmitTimer = 1;
jint InterfaceList::miscTransmitAt = 0;
jvm::Ref<HashTable> InterfaceList::openInterfaces;
jvm::Ref<Component> InterfaceList::gameViewportComponent;
jvm::Ref<Component> InterfaceList::clickedInventoryComponent;
jvm::Ref<Component> InterfaceList::mouseOverInventoryInterface;
jint InterfaceList::clickedInventoryComponentY = 0;
jvm::Ref<Component> InterfaceList::dragTargetComponent;
jint InterfaceList::menuWidth;
jint InterfaceList::menuHeight;
jint InterfaceList::menuY;
jint InterfaceList::dragParentY = -1;
jint InterfaceList::clickedInventoryComponentCycle = 0;
jint InterfaceList::clickedInventoryComponentX = 0;
jvm::Ref<Component> InterfaceList::hoveredComponent;
jint InterfaceList::menuX;
jboolean InterfaceList::dragParentFound = false;
jint InterfaceList::mouseOverInventoryObjectIndex = 0;
jboolean InterfaceList::draggingClickedInventoryObject = false;
jint InterfaceList::viewportX = -1;
jint InterfaceList::currentRenderLoop = -2;
jint InterfaceList::worldMapDragStartX;
jint InterfaceList::worldMapDragStartY;
jint InterfaceList::dragSourceY = -1;
jint InterfaceList::worldMapDragState = 0;
jint InterfaceList::dragSourceX = -1;
jint InterfaceList::scrollbarDragMargin = 0;
jboolean InterfaceList::scrollbarDragging = false;
jboolean InterfaceList::dragSourceFound = false;
jint InterfaceList::currentCursorId = -1;
jint InterfaceList::clickOffsetX;
jboolean InterfaceList::useStyledMenu = false;

InterfaceList::InterfaceList() {
}

InterfaceList::~InterfaceList() {
}

// client!ab.a (ZLclient!ve;Lclient!ve;Lclient!ve;Lclient!ve;)V
void InterfaceList::init(jvm::Ref<Js5> fontProvider, jvm::Ref<Js5> spriteProvider, jvm::Ref<Js5> interfaceProvider, jvm::Ref<Js5> modelProvider) {
    InterfaceList::spriteProvider = spriteProvider;
    InterfaceList::fontProvider = fontProvider;
    InterfaceList::interfaceProvider = interfaceProvider;
    InterfaceList::modelProvider = modelProvider;
    InterfaceList::components = jvm::JArray<jvm::JArray<jvm::Ref<Component> > >(interfaceProvider->capacity());
    InterfaceList::interfaceLoaded = jvm::JArray<jboolean>(interfaceProvider->capacity());
}

// client!ig.a (BI)V
void InterfaceList::unload(jint interfaceId) {
    if ((interfaceId == -1) || !InterfaceList::interfaceLoaded[interfaceId]) {
        return;
    }
    InterfaceList::interfaceProvider->discardUnpacked(interfaceId);
    if (InterfaceList::components[interfaceId] == nullptr) {
        return;
    }
    jboolean canUnload = true;
    for (jint i = 0; i < InterfaceList::components[interfaceId].length(); i++) {
        if (InterfaceList::components[interfaceId][i] != nullptr) {
            if (InterfaceList::components[interfaceId][i]->type == 2) {
                canUnload = false;
            } else {
                InterfaceList::components[interfaceId][i] = nullptr;
            }
        }
    }
    if (canUnload) {
        InterfaceList::components[interfaceId] = nullptr;
    }
    InterfaceList::interfaceLoaded[interfaceId] = false;
}

// client!tm.b (II)Z
jboolean InterfaceList::load(jint interfaceId) {
    if (InterfaceList::interfaceLoaded[interfaceId]) {
        return true;
    }
    if (InterfaceList::interfaceProvider->isGroupReady(interfaceId)) {
        jint fileCount = InterfaceList::interfaceProvider->getGroupCapacity(interfaceId);
        if (fileCount == 0) {
            InterfaceList::interfaceLoaded[interfaceId] = true;
            return true;
        }
        if (InterfaceList::components[interfaceId] == nullptr) {
            InterfaceList::components[interfaceId] = jvm::JArray<jvm::Ref<Component> >(fileCount);
        }
        for (jint i = 0; i < fileCount; i++) {
            if (InterfaceList::components[interfaceId][i] == nullptr) {
                jvm::JArray<jbyte> data = InterfaceList::interfaceProvider->fetchFile(interfaceId, i);
                if (data != nullptr) {
                    jvm::Ref<Component> component = InterfaceList::components[interfaceId][i] = jvm::jnew<Component>();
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
        InterfaceList::interfaceLoaded[interfaceId] = true;
        return true;
    } else {
        return false;
    }
}

// client!eb.d (I)V
void InterfaceList::reset() {
    InterfaceList::components = jvm::JArray<jvm::JArray<jvm::Ref<Component> > >(InterfaceList::interfaceProvider->capacity());
    InterfaceList::interfaceLoaded = jvm::JArray<jboolean>(InterfaceList::interfaceProvider->capacity());
}

// client!i.i (Z)V
void InterfaceList::redrawActiveInterfaces() {
    for (jvm::Ref<ComponentPointer> ptr = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->head()); ptr != nullptr; ptr = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->next())) {
        jint interfaceId = ptr->interfaceId;
        if (InterfaceList::load(interfaceId)) {
            jboolean isIf3 = true;
            jvm::JArray<jvm::Ref<Component> > comps = InterfaceList::components[interfaceId];
            jint parentId = 0;
            for (parentId = 0; parentId < comps.length(); parentId++) {
                if (comps[parentId] != nullptr) {
                    isIf3 = comps[parentId]->if3;
                    break;
                }
            }
            if (!isIf3) {
                parentId = (jint)ptr->key;
                jvm::Ref<Component> parent = InterfaceList::getComponent(parentId);
                if (parent != nullptr) {
                    InterfaceList::redraw(parent);
                }
            }
        }
    }
}

void InterfaceList::fullRedrawAllInterfaces() {
    for (jint i = 0; i < InterfaceList::components.length(); i++) {
        if (InterfaceList::components[i] == nullptr) {
            InterfaceList::load(i);
        }
        if (InterfaceList::components[i] == nullptr) {
            continue;
        }
        for (jint j = 0; j < InterfaceList::components[i].length(); j++) {
            if (InterfaceList::components[i][j] != nullptr) {
                InterfaceList::redraw(InterfaceList::components[i][j]);
            }
        }
    }
}

// client!af.a (BI)Lclient!be;
jvm::Ref<Component> InterfaceList::getComponent(jint id) {
    try {
        jint parent = id >> 16;
        jint child = id & 0xFFFF;
        if ((InterfaceList::components.length() <= parent) || (parent < 0)) {
            return nullptr;
        }
        if ((InterfaceList::components[parent] == nullptr) || (InterfaceList::components[parent].length() <= child) || (InterfaceList::components[parent][child] == nullptr)) {
            jboolean success = InterfaceList::load(parent);
            if (!success) {
                return nullptr;
            }
        }
        if (InterfaceList::components[parent].length() <= child) {
            return nullptr;
        }
        return InterfaceList::components[parent][child];
    } catch (const jvm::Exception& ex) {
        jvm::printStackTrace(ex);
        return nullptr;
    }
}

// client!client.b (Lclient!be;)Lclient!bf;
jvm::Ref<ServerActiveProperties> InterfaceList::getServerActiveProperties(jvm::Ref<Component> component) {
    jvm::Ref<ServerActiveProperties> props = jvm::jcast<ServerActiveProperties>(InterfaceList::properties->get(((jlong)component->id << 32) + (jlong)component->createdComponentId));
    return props == nullptr ? component->properties : props;
}

// client!dg.a (ILclient!be;)V
void InterfaceList::redraw(jvm::Ref<Component> component) {
    if (InterfaceList::currentRenderLoop == component->rectangleLoop) {
        InterfaceList::rectangleDirty[component->rectangle] = true;
    }
}

// client!qj.a (Lclient!be;BI)Lclient!na;
jvm::Ref<JagString> InterfaceList::getOp(jvm::Ref<Component> component, jint opIndex) {
    if (!InterfaceList::getServerActiveProperties(component)->isButtonEnabled(opIndex) && component->onOptionClick == nullptr) {
        return nullptr;
    } else if ((component->ops == nullptr) || (component->ops.length() <= opIndex) || (component->ops[opIndex] == nullptr) || (component->ops[opIndex]->trim()->length() == 0)) {
        return Cheat::qaOpTest ? JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{InterfaceList::HIDDEN_OPTION_PREFIX, JagString::parseInt(opIndex)}) : jvm::Ref<JagString>();
    } else {
        return component->ops[opIndex];
    }
}

// client!qf.a (BII)Lclient!be;
jvm::Ref<Component> InterfaceList::getComponent(jint parentId, jint childId) {
    jvm::Ref<Component> parent = InterfaceList::getComponent(parentId);
    if (childId == -1) {
        return parent;
    } else if ((parent == nullptr) || (parent->createdComponents == nullptr) || (parent->createdComponents.length() <= childId)) {
        return nullptr;
    } else {
        return parent->createdComponents[childId];
    }
}

// client!gg.e (II)V
void InterfaceList::resetAnimations(jint interfaceId) {
    if (!InterfaceList::load(interfaceId)) {
        return;
    }
    jvm::JArray<jvm::Ref<Component> > children = InterfaceList::components[interfaceId];
    for (jint i = 0; i < children.length(); i++) {
        jvm::Ref<Component> child = children[i];
        if (child != nullptr) {
            child->seqNextFrame = 1;
            child->seqFrame = 0;
            child->seqCycle = 0;
        }
    }
}

// client!rb.a (ZB)V
void InterfaceList::layoutTopLevel(jboolean forceResize) {
    InterfaceList::layoutInterface(GameShell::canvasHeight, forceResize, InterfaceList::topLevelInterface, GameShell::canvasWidth);
}

// client!ta.a (IZIII)V
void InterfaceList::layoutInterface(jint height, jboolean forceResize, jint interfaceId, jint width) {
    if (InterfaceList::load(interfaceId)) {
        InterfaceList::layoutComponents(-1, forceResize, width, height, InterfaceList::components[interfaceId]);
    }
}

// client!bg.a (Lclient!be;ZI)V
void InterfaceList::layoutComponent(jvm::Ref<Component> component, jboolean forceResize) {
    jint scrollW = component->scrollMaxH == 0 ? component->width : component->scrollMaxH;
    jint scrollH = component->scrollMaxV == 0 ? component->height : component->scrollMaxV;
    InterfaceList::layoutComponents(component->id, forceResize, scrollW, scrollH, InterfaceList::components[component->id >> 16]);
    if (component->createdComponents != nullptr) {
        InterfaceList::layoutComponents(component->id, forceResize, scrollW, scrollH, component->createdComponents);
    }
    jvm::Ref<ComponentPointer> ptr = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->get((jlong)component->id));
    if (ptr != nullptr) {
        InterfaceList::layoutInterface(scrollH, forceResize, ptr->interfaceId, scrollW);
    }
}

// client!vk.a (IZIII[Lclient!be;)V
void InterfaceList::layoutComponents(jint overlayerId, jboolean forceResize, jint width, jint height, jvm::JArray<jvm::Ref<Component> > children) {
    for (jint i = 0; i < children.length(); i++) {
        jvm::Ref<Component> child = children[i];
        if (child != nullptr && child->overlayer == overlayerId) {
            InterfaceList::calculateSize(height, width, child, forceResize);
            InterfaceList::calculatePosition(child, height, width);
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
                InterfaceList::layoutComponent(child, forceResize);
            }
        }
    }
}

// client!fn.c (II)V
void InterfaceList::runOnLoadScripts(jint interfaceId) {
    if ((interfaceId == -1) || !InterfaceList::load(interfaceId)) {
        return;
    }
    jvm::JArray<jvm::Ref<Component> > children = InterfaceList::components[interfaceId];
    for (jint i = 0; i < children.length(); i++) {
        jvm::Ref<Component> child = children[i];
        if (child->onLoad != nullptr) {
            jvm::Ref<HookRequest> hookRequest = jvm::jnew<HookRequest>();
            hookRequest->arguments = child->onLoad;
            hookRequest->source = child;
            ScriptRunner::run(2000000, hookRequest);
        }
    }
}

// client!ke.a (ZLclient!wk;Z)V
void InterfaceList::closeInterface(jboolean shouldUnload, jvm::Ref<ComponentPointer> pointer) {
    jint componentId = (jint)pointer->key;
    jint interfaceId = pointer->interfaceId;
    pointer->unlink();
    if (shouldUnload) {
        InterfaceList::unload(interfaceId);
    }
    InterfaceList::removeProperties(interfaceId);
    jvm::Ref<Component> component = InterfaceList::getComponent(componentId);
    if (component != nullptr) {
        InterfaceList::redraw(component);
    }
    jint menuSize = MiniMenu::size;
    jint maxWidth = 0;
    for (maxWidth = 0; maxWidth < menuSize; maxWidth++) {
        if (InterfaceList::isInterfaceAction(MiniMenu::actions[maxWidth])) {
            MiniMenu::remove(maxWidth);
        }
    }
    if (MiniMenu::size == 1) {
        Cs1ScriptRunner::isMenuOpen = false;
        InterfaceList::redrawScreen(InterfaceList::menuX, InterfaceList::menuWidth, InterfaceList::menuY, InterfaceList::menuHeight);
    } else {
        InterfaceList::redrawScreen(InterfaceList::menuX, InterfaceList::menuWidth, InterfaceList::menuY, InterfaceList::menuHeight);
        maxWidth = Fonts::b12Full->getStringWidth(LocalizedText::CHOOSE_OPTION);
        for (jint i = 0; i < MiniMenu::size; i++) {
            jint opWidth = Fonts::b12Full->getStringWidth(MiniMenu::getOp(i));
            if (maxWidth < opWidth) {
                maxWidth = opWidth;
            }
        }
        InterfaceList::menuHeight = MiniMenu::size * 15 + (InterfaceList::useStyledMenu ? 26 : 22);
        InterfaceList::menuWidth = maxWidth + 8;
    }
    if (InterfaceList::topLevelInterface != -1) {
        InterfaceList::runScripts(1, InterfaceList::topLevelInterface);
    }
}

// client!ii.a (Lclient!be;III)V
void InterfaceList::calculatePosition(jvm::Ref<Component> component, jint parentH, jint parentW) {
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
    if (!Cheat::qaOpTest || (InterfaceList::getServerActiveProperties(component)->events == 0 && component->type != 0)) {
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

// client!fn.a (ILclient!be;)V
void InterfaceList::update(jvm::Ref<Component> component) {
    jvm::Ref<Component> parent = InterfaceList::getParent(component);
    jint parentW = 0;
    jint parentH = 0;
    if (parent == nullptr) {
        parentH = GameShell::canvasHeight;
        parentW = GameShell::canvasWidth;
    } else {
        parentH = parent->height;
        parentW = parent->width;
    }
    InterfaceList::calculateSize(parentH, parentW, component, false);
    InterfaceList::calculatePosition(component, parentH, parentW);
}

// client!lk.a (IIILclient!be;Z)V
void InterfaceList::calculateSize(jint parentH, jint parentW, jvm::Ref<Component> component, jboolean triggerResize) {
    jint oldW = component->width;
    jint oldH = component->height;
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
    if (Cheat::qaOpTest && ((InterfaceList::getServerActiveProperties(component)->events != 0) || (component->type == 0))) {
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
        InterfaceList::gameViewportComponent = component;
    }
    if (triggerResize && component->onResize != nullptr && ((oldW != component->width) || (component->height != oldH))) {
        jvm::Ref<HookRequest> hookRequest = jvm::jnew<HookRequest>();
        hookRequest->arguments = component->onResize;
        hookRequest->source = component;
        InterfaceList::lowPriorityRequests->addTail(hookRequest);
    }
}

// client!wl.a (Lclient!be;I)Lclient!be;
jvm::Ref<Component> InterfaceList::getParent(jvm::Ref<Component> component) {
    if (component->overlayer != -1) {
        return InterfaceList::getComponent(component->overlayer);
    }
    jint interfaceId = jvm::iushr(component->id, 16);
    jvm::Ref<HashTableIterator> iter = jvm::jnew<HashTableIterator>(InterfaceList::openInterfaces);
    for (jvm::Ref<ComponentPointer> ptr = jvm::jcast<ComponentPointer>(iter->first()); ptr != nullptr; ptr = jvm::jcast<ComponentPointer>(iter->next())) {
        if (interfaceId == ptr->interfaceId) {
            return InterfaceList::getComponent((jint)ptr->key);
        }
    }
    return nullptr;
}

// client!kf.a (IIBII)V
void InterfaceList::redrawScreen(jint x, jint w, jint y, jint h) {
    for (jint i = 0; i < InterfaceList::rectangles; i++) {
        if (InterfaceList::rectangleWidth[i] + InterfaceList::rectangleX[i] > x && w + x > InterfaceList::rectangleX[i] && y < InterfaceList::rectangleHeight[i] + InterfaceList::rectangleY[i] && InterfaceList::rectangleY[i] < y + h) {
            InterfaceList::rectangleDirty[i] = true;
        }
    }
}

// client!we.b (BI)V
void InterfaceList::removeProperties(jint interfaceId) {
    for (jvm::Ref<Node> node = InterfaceList::properties->head(); node != nullptr; node = InterfaceList::properties->next()) {
        if (((node->key >> 48) & INT64_C(65535)) == (jlong)interfaceId) {
            node->unlink();
        }
    }
}

// client!ed.a (III)V
void InterfaceList::runScripts(jint scriptId, jint interfaceId) {
    if (InterfaceList::load(interfaceId)) {
        InterfaceList::runScriptsRecursive(InterfaceList::components[interfaceId], scriptId);
    }
}

// client!aa.a ([Lclient!be;ZI)V
void InterfaceList::runScriptsRecursive(jvm::JArray<jvm::Ref<Component> > children, jint scriptId) {
    for (jint i = 0; i < children.length(); i++) {
        jvm::Ref<Component> child = children[i];
        if (child != nullptr) {
            if (child->type == 0) {
                if (child->createdComponents != nullptr) {
                    InterfaceList::runScriptsRecursive(child->createdComponents, scriptId);
                }
                jvm::Ref<ComponentPointer> ptr = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->get((jlong)child->id));
                if (ptr != nullptr) {
                    InterfaceList::runScripts(scriptId, ptr->interfaceId);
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
                    jvm::Ref<Component> parent = InterfaceList::getComponent(child->id);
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

// client!eg.a (IIIIIIII)V
void InterfaceList::processSubInterface(jint scrollY, jint y, jint scrollX, jint h, jint interfaceId, jint x, jint w) {
    if (InterfaceList::load(interfaceId)) {
        InterfaceList::processComponents(InterfaceList::components[interfaceId], -1, x, y, h, w, scrollY, scrollX);
    }
}

// client!client.a ([Lclient!be;IIIIIII)V
void InterfaceList::processComponents(jvm::JArray<jvm::Ref<Component> > children, jint overlayerId, jint clipLeft, jint clipTop, jint clipRight, jint clipBottom, jint parentX, jint parentY) {
    for (jint i = 0; i < children.length(); i++) {
        jvm::Ref<Component> component = children[i];
        if (component != nullptr && component->overlayer == overlayerId && (!component->if3 || (component->type == 0) || component->hasEventHandlers || (InterfaceList::getServerActiveProperties(component)->events != 0) || (component == Cs1ScriptRunner::dragParentComponent) || (component->clientCode == 1338)) && (!component->if3 || !InterfaceList::isHidden(component))) {
            jint absX = component->x + parentX;
            jint absY = component->y + parentY;
            jint left = 0;
            jint top = 0;
            jint right = 0;
            jint bottom = 0;
            if (component->type == 2) {
                left = clipLeft;
                top = clipTop;
                right = clipRight;
                bottom = clipBottom;
            } else {
                jint compRight = absX + component->width;
                jint compBottom = absY + component->height;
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
                InterfaceList::dragSourceFound = true;
                InterfaceList::dragSourceX = absX;
                InterfaceList::dragSourceY = absY;
            }
            if (!component->if3 || (left < right && top < bottom)) {
                if (component->type == 0) {
                    if (!component->if3 && InterfaceList::isHidden(component) && InterfaceList::hoveredComponent != component) {
                        continue;
                    }
                    if (component->noClickThrough && Mouse::lastMouseX >= left && Mouse::lastMouseY >= top && Mouse::lastMouseX < right && Mouse::lastMouseY < bottom) {
                        for (jvm::Ref<HookRequest> req = jvm::jcast<HookRequest>(InterfaceList::lowPriorityRequests->head()); req != nullptr; req = jvm::jcast<HookRequest>(InterfaceList::lowPriorityRequests->next())) {
                            if (req->cancelOnMouseExit) {
                                req->unlink();
                                req->source->mouseOver = false;
                            }
                        }
                        if (Cs1ScriptRunner::dragElapsedTicks == 0) {
                            Cs1ScriptRunner::draggedComponent = nullptr;
                            Cs1ScriptRunner::dragParentComponent = nullptr;
                        }
                        InterfaceList::worldMapDragState = 0;
                    }
                }
                if (component->if3) {
                    jboolean isHovered = false;
                    isHovered = Mouse::lastMouseX >= left && Mouse::lastMouseY >= top && Mouse::lastMouseX < right && Mouse::lastMouseY < bottom;
                    jboolean isPressed = Mouse::pressedButton == 1 && isHovered;
                    jboolean isClicked = Mouse::clickButton == 1 && Mouse::clickX >= left && Mouse::clickY >= top && Mouse::clickX < right && Mouse::clickY < bottom;
                    jint j = 0;
                    jint k = 0;
                    if (component->keyCodes != nullptr) {
                        for (j = 0; j < component->keyCodes.length(); j++) {
                            if (Keyboard::pressedKeys[component->keyCodes[j]]) {
                                if ((component->keyRepeatTimers == nullptr) || (client::loop >= component->keyRepeatTimers[j])) {
                                    jbyte modifier = component->keyModifiers[j];
                                    if ((modifier == 0) || ((((modifier & 0x2) == 0) || Keyboard::pressedKeys[Keyboard::KEY_ALT]) && (((modifier & 0x1) == 0) || Keyboard::pressedKeys[Keyboard::KEY_CTRL]) && (((modifier & 0x4) == 0) || Keyboard::pressedKeys[Keyboard::KEY_SHIFT]))) {
                                        ClientProt::sendButtonClick(JagString::EMPTY, -1, j + 1, component->id);
                                        k = component->keyRepeatDelays[j];
                                        if (component->keyRepeatTimers == nullptr) {
                                            component->keyRepeatTimers = jvm::JArray<jint>(component->keyCodes.length());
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
                        InterfaceList::dragTargetComponent = component;
                    }
                    if (component == Cs1ScriptRunner::dragParentComponent) {
                        InterfaceList::dragParentFound = true;
                        Cs1ScriptRunner::dragBoundsMinX = absX;
                        InterfaceList::dragParentY = absY;
                    }
                    if (component->hasEventHandlers || (component->clientCode != 0)) {
                        jvm::Ref<HookRequest> request;
                        if (isHovered && MouseWheel::wheelRotation != 0 && component->onScroll != nullptr) {
                            request = jvm::jnew<HookRequest>();
                            request->cancelOnMouseExit = true;
                            request->source = component;
                            request->mouseY = MouseWheel::wheelRotation;
                            request->arguments = component->onScroll;
                            InterfaceList::lowPriorityRequests->addTail(request);
                        }
                        if ((Cs1ScriptRunner::draggedComponent != nullptr) || (InterfaceList::clickedInventoryComponent != nullptr) || Cs1ScriptRunner::isMenuOpen || (component->clientCode != 1400 && InterfaceList::worldMapDragState > 0)) {
                            isClicked = false;
                            isPressed = false;
                            isHovered = false;
                        }
                        jint skill = 0;
                        if (component->clientCode != 0) {
                            if (component->clientCode == 1337) {
                                InterfaceList::gameViewportComponent = component;
                                InterfaceList::redraw(component);
                                continue;
                            }
                            if (component->clientCode == 1338) {
                                if (isClicked) {
                                    InterfaceList::clickOffsetX = Mouse::clickX - absX;
                                    MiniMenu::clickOffsetY = Mouse::clickY - absY;
                                }
                                continue;
                            }
                            if (component->clientCode == 1400) {
                                WorldMap::component = component;
                                if (isClicked) {
                                    if (Keyboard::pressedKeys[Keyboard::KEY_CTRL] && LoginManager::staffModLevel > 0) {
                                        j = jvm::d2i(((jdouble)(Mouse::clickX - absX - component->width / 2) * 2.0 / (jdouble)WorldMap::zoom));
                                        skill = jvm::d2i(((jdouble)(Mouse::clickY - absY - component->height / 2) * 2.0 / (jdouble)WorldMap::zoom));
                                        k = WorldMap::viewX + j;
                                        jint mapY = WorldMap::viewY + skill;
                                        jint tileX = k + WorldMap::originX;
                                        jint tileY = WorldMap::length + WorldMap::originY - mapY - 1;
                                        Cheat::teleport(tileX, tileY, 0);
                                        ClientProt::closeWidget();
                                        continue;
                                    }
                                    InterfaceList::worldMapDragState = 1;
                                    Cs1ScriptRunner::dragStartMouseX = Mouse::lastMouseX;
                                    Cs1ScriptRunner::dragStartMouseY = Mouse::lastMouseY;
                                    continue;
                                }
                                if (isPressed && InterfaceList::worldMapDragState > 0) {
                                    if (InterfaceList::worldMapDragState == 1 && ((Cs1ScriptRunner::dragStartMouseX != Mouse::lastMouseX) || (Cs1ScriptRunner::dragStartMouseY != Mouse::lastMouseY))) {
                                        InterfaceList::worldMapDragStartX = WorldMap::viewX;
                                        InterfaceList::worldMapDragStartY = WorldMap::viewY;
                                        InterfaceList::worldMapDragState = 2;
                                    }
                                    if (InterfaceList::worldMapDragState == 2) {
                                        WorldMap::setViewX(InterfaceList::worldMapDragStartX + jvm::d2i(((jdouble)(Cs1ScriptRunner::dragStartMouseX - Mouse::lastMouseX) * 2.0 / (jdouble)WorldMap::targetZoom)));
                                        WorldMap::setViewY(InterfaceList::worldMapDragStartY + jvm::d2i(((jdouble)(Cs1ScriptRunner::dragStartMouseY - Mouse::lastMouseY) * 2.0 / (jdouble)WorldMap::targetZoom)));
                                    }
                                    continue;
                                }
                                InterfaceList::worldMapDragState = 0;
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
                                    InterfaceList::redraw(component);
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
                                InterfaceList::lowPriorityRequests->addTail(request);
                            }
                        }
                        if (component->dragging && isPressed && component->onDrag != nullptr) {
                            request = jvm::jnew<HookRequest>();
                            request->cancelOnMouseExit = true;
                            request->source = component;
                            request->mouseX = Mouse::lastMouseX - absX;
                            request->mouseY = Mouse::lastMouseY - absY;
                            request->arguments = component->onDrag;
                            InterfaceList::lowPriorityRequests->addTail(request);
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
                                InterfaceList::mediumPriorityRequests->addTail(request);
                            }
                        }
                        if (isPressed && component->onHold != nullptr) {
                            request = jvm::jnew<HookRequest>();
                            request->cancelOnMouseExit = true;
                            request->source = component;
                            request->mouseX = Mouse::lastMouseX - absX;
                            request->mouseY = Mouse::lastMouseY - absY;
                            request->arguments = component->onHold;
                            InterfaceList::lowPriorityRequests->addTail(request);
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
                                InterfaceList::lowPriorityRequests->addTail(request);
                            }
                        }
                        if (component->mouseOver && isHovered && component->onMouseRepeat != nullptr) {
                            request = jvm::jnew<HookRequest>();
                            request->cancelOnMouseExit = true;
                            request->source = component;
                            request->mouseX = Mouse::lastMouseX - absX;
                            request->mouseY = Mouse::lastMouseY - absY;
                            request->arguments = component->onMouseRepeat;
                            InterfaceList::lowPriorityRequests->addTail(request);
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
                                InterfaceList::mediumPriorityRequests->addTail(request);
                            }
                        }
                        if (component->onTimer != nullptr) {
                            request = jvm::jnew<HookRequest>();
                            request->source = component;
                            request->arguments = component->onTimer;
                            InterfaceList::highPriorityRequests->addTail(request);
                        }
                        jvm::Ref<HookRequest> request2;
                        if (component->onVarcTransmit != nullptr && VarcDomain::updatedVarcsWriterIndex > component->updatedVarcsReaderIndex) {
                            if ((component->varcTriggers == nullptr) || (VarcDomain::updatedVarcsWriterIndex - component->updatedVarcsReaderIndex > 32)) {
                                request = jvm::jnew<HookRequest>();
                                request->source = component;
                                request->arguments = component->onVarcTransmit;
                                InterfaceList::lowPriorityRequests->addTail(request);
                            } else {
                                for (j = component->updatedVarcsReaderIndex; j < VarcDomain::updatedVarcsWriterIndex; j++) {
                                    skill = VarcDomain::updatedVarcs[j & 0x1F];
                                    for (k = 0; k < component->varcTriggers.length(); k++) {
                                        if (component->varcTriggers[k] == skill) {
                                            request2 = jvm::jnew<HookRequest>();
                                            request2->source = component;
                                            request2->arguments = component->onVarcTransmit;
                                            InterfaceList::lowPriorityRequests->addTail(request2);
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
                                InterfaceList::lowPriorityRequests->addTail(request);
                            } else {
                                for (j = component->updatedVarcstrsReaderIndex; j < VarcDomain::updatedVarcstrsWriterIndex; j++) {
                                    skill = VarcDomain::updatedVarcstrs[j & 0x1F];
                                    for (k = 0; k < component->varcstrTriggers.length(); k++) {
                                        if (component->varcstrTriggers[k] == skill) {
                                            request2 = jvm::jnew<HookRequest>();
                                            request2->source = component;
                                            request2->arguments = component->onVarcstrTransmit;
                                            InterfaceList::lowPriorityRequests->addTail(request2);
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
                                InterfaceList::lowPriorityRequests->addTail(request);
                            } else {
                                for (j = component->updatedVarpsReaderIndex; j < VarpDomain::updatedVarpsWriterIndex; j++) {
                                    skill = VarpDomain::updatedVarps[j & 0x1F];
                                    for (k = 0; k < component->varpTriggers.length(); k++) {
                                        if (component->varpTriggers[k] == skill) {
                                            request2 = jvm::jnew<HookRequest>();
                                            request2->source = component;
                                            request2->arguments = component->onVarpTransmit;
                                            InterfaceList::lowPriorityRequests->addTail(request2);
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
                                InterfaceList::lowPriorityRequests->addTail(request);
                            } else {
                                for (j = component->updatedInventoriesReaderIndex; j < Inv::updatedInventoriesWriterIndex; j++) {
                                    skill = Inv::updatedInventories[j & 0x1F];
                                    for (k = 0; k < component->inventoryTriggers.length(); k++) {
                                        if (component->inventoryTriggers[k] == skill) {
                                            request2 = jvm::jnew<HookRequest>();
                                            request2->source = component;
                                            request2->arguments = component->onInvTransmit;
                                            InterfaceList::lowPriorityRequests->addTail(request2);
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
                                InterfaceList::lowPriorityRequests->addTail(request);
                            } else {
                                for (j = component->updatedStatsReaderIndex; j < PlayerSkillXpTable::updatedStatsWriterIndex; j++) {
                                    skill = PlayerSkillXpTable::updatedStats[j & 0x1F];
                                    for (k = 0; k < component->statTriggers.length(); k++) {
                                        if (component->statTriggers[k] == skill) {
                                            request2 = jvm::jnew<HookRequest>();
                                            request2->source = component;
                                            request2->arguments = component->onStatTransmit;
                                            InterfaceList::lowPriorityRequests->addTail(request2);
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
                            InterfaceList::lowPriorityRequests->addTail(request);
                        }
                        if (FriendsList::transmitAt > component->lastTransmitTimer && component->onFriendTransmit != nullptr) {
                            request = jvm::jnew<HookRequest>();
                            request->source = component;
                            request->arguments = component->onFriendTransmit;
                            InterfaceList::lowPriorityRequests->addTail(request);
                        }
                        if (ClanChat::transmitAt > component->lastTransmitTimer && component->onClanTransmit != nullptr) {
                            request = jvm::jnew<HookRequest>();
                            request->source = component;
                            request->arguments = component->onClanTransmit;
                            InterfaceList::lowPriorityRequests->addTail(request);
                        }
                        if (StockMarketManager::transmitAt > component->lastTransmitTimer && component->onStockTransmit != nullptr) {
                            request = jvm::jnew<HookRequest>();
                            request->source = component;
                            request->arguments = component->onStockTransmit;
                            InterfaceList::lowPriorityRequests->addTail(request);
                        }
                        if (InterfaceList::miscTransmitAt > component->lastTransmitTimer && component->onMiscTransmit != nullptr) {
                            request = jvm::jnew<HookRequest>();
                            request->source = component;
                            request->arguments = component->onMiscTransmit;
                            InterfaceList::lowPriorityRequests->addTail(request);
                        }
                        component->lastTransmitTimer = InterfaceList::transmitTimer;
                        if (component->onKey != nullptr) {
                            for (j = 0; j < InterfaceList::keyQueueSize; j++) {
                                jvm::Ref<HookRequest> keyRequest = jvm::jnew<HookRequest>();
                                keyRequest->source = component;
                                keyRequest->keyCode = InterfaceList::keyCodes[j];
                                keyRequest->keyChar = InterfaceList::keyChars[j];
                                keyRequest->arguments = component->onKey;
                                InterfaceList::lowPriorityRequests->addTail(keyRequest);
                            }
                        }
                        if (Camera::splineJustFinished && component->onMinimapUnlock != nullptr) {
                            request = jvm::jnew<HookRequest>();
                            request->source = component;
                            request->arguments = component->onMinimapUnlock;
                            InterfaceList::lowPriorityRequests->addTail(request);
                        }
                    }
                }
                if (!component->if3 && Cs1ScriptRunner::draggedComponent == nullptr && InterfaceList::clickedInventoryComponent == nullptr && !Cs1ScriptRunner::isMenuOpen) {
                    if (((component->hoverOverlayer >= 0) || (component->overColor != 0)) && Mouse::lastMouseX >= left && Mouse::lastMouseY >= top && Mouse::lastMouseX < right && Mouse::lastMouseY < bottom) {
                        if (component->hoverOverlayer >= 0) {
                            InterfaceList::hoveredComponent = children[component->hoverOverlayer];
                        } else {
                            InterfaceList::hoveredComponent = component;
                        }
                    }
                    if (component->type == 8 && Mouse::lastMouseX >= left && Mouse::lastMouseY >= top && Mouse::lastMouseX < right && Mouse::lastMouseY < bottom) {
                        Protocol::tooltipComponent = component;
                    }
                    if (component->scrollMaxV > component->height) {
                        InterfaceList::handleScrollbar(Mouse::lastMouseY, component->height, component, Mouse::lastMouseX, absX + component->width, absY, component->scrollMaxV);
                    }
                }
                if (component->type == 0) {
                    InterfaceList::processComponents(children, component->id, left, top, right, bottom, absX - component->scrollX, absY - component->scrollY);
                    if (component->createdComponents != nullptr) {
                        InterfaceList::processComponents(component->createdComponents, component->id, left, top, right, bottom, absX - component->scrollX, absY - component->scrollY);
                    }
                    jvm::Ref<ComponentPointer> subPtr = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->get((jlong)component->id));
                    if (subPtr != nullptr) {
                        InterfaceList::processSubInterface(absX, top, absY, right, subPtr->interfaceId, left, bottom);
                    }
                }
            }
        }
    }
}

// client!aa.a (SI)Z
jboolean InterfaceList::isInterfaceAction(jshort actionCode) {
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

// client!fm.a (ZI)V
void InterfaceList::resetToLoginScreen(jboolean fullReset) {
    if (fullReset) {
        if (InterfaceList::topLevelInterface != -1) {
            InterfaceList::unload(InterfaceList::topLevelInterface);
        }
        for (jvm::Ref<ComponentPointer> ptr = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->head()); ptr != nullptr; ptr = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->next())) {
            InterfaceList::closeInterface(true, ptr);
        }
        InterfaceList::topLevelInterface = -1;
        InterfaceList::openInterfaces = jvm::jnew<HashTable>(8);
        InterfaceList::reset();
        InterfaceList::topLevelInterface = LoginManager::loginScreenId;
        InterfaceList::layoutTopLevel(false);
        ScriptRunner::forceRedrawAllRectangles();
        InterfaceList::runOnLoadScripts(InterfaceList::topLevelInterface);
    }
    MiniMenu::defaultCursorId = -1;
    InterfaceList::setCursor(ScriptRunner::scriptCursorId);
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

// client!jg.a (IBIII)V
void InterfaceList::forceRedrawScreen(jint x, jint y, jint h, jint w) {
    for (jint i = 0; i < InterfaceList::rectangles; i++) {
        if (x < InterfaceList::rectangleX[i] + InterfaceList::rectangleWidth[i] && x + w > InterfaceList::rectangleX[i] && InterfaceList::rectangleY[i] + InterfaceList::rectangleHeight[i] > y && InterfaceList::rectangleY[i] < h + y) {
            InterfaceList::rectangleRedraw[i] = true;
        }
    }
}

// client!jm.a (Z)V
void InterfaceList::updateLoginScreen() {
    if (InterfaceList::topLevelInterface != -1) {
        InterfaceList::updateAnimations(InterfaceList::topLevelInterface);
    }
    for (jint i = 0; i < InterfaceList::rectangles; i++) {
        if (InterfaceList::rectangleDirty[i]) {
            InterfaceList::rectangleRedraw[i] = true;
        }
        InterfaceList::rectangleDirtySnapshot[i] = InterfaceList::rectangleDirty[i];
        InterfaceList::rectangleDirty[i] = false;
    }
    Cs1ScriptRunner::gameSceneTooltipX = -1;
    InterfaceList::mouseOverInventoryInterface = nullptr;
    InterfaceList::currentRenderLoop = client::loop;
    if (GlRenderer::enabled) {
        ScriptRunner::glSceneNeedsRender = true;
    }
    InterfaceList::viewportX = -1;
    if (InterfaceList::topLevelInterface != -1) {
        InterfaceList::rectangles = 0;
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

// client!client.a (Lclient!be;)Lclient!be;
jvm::Ref<Component> InterfaceList::getDragRenderParent(jvm::Ref<Component> component) {
    jint depth = InterfaceList::getServerActiveProperties(component)->getDragDepth();
    if (depth == 0) {
        return nullptr;
    }
    for (jint i = 0; i < depth; i++) {
        component = InterfaceList::getComponent(component->overlayer);
        if (component == nullptr) {
            return nullptr;
        }
    }
    return component;
}

// client!client.c (Lclient!be;)Z
jboolean InterfaceList::isHidden(jvm::Ref<Component> component) {
    if (Cheat::qaOpTest) {
        if (InterfaceList::getServerActiveProperties(component)->events != 0) {
            return false;
        }
        if (component->type == 0) {
            return false;
        }
    }
    return component->hidden;
}

// client!tc.a (IILclient!be;BIIII)V
void InterfaceList::handleScrollbar(jint mouseY, jint scrollbarH, jvm::Ref<Component> component, jint mouseX, jint barX, jint barY, jint scrollRange) {
    if (InterfaceList::scrollbarDragging) {
        InterfaceList::scrollbarDragMargin = 32;
    } else {
        InterfaceList::scrollbarDragMargin = 0;
    }
    InterfaceList::scrollbarDragging = false;
    jint thumbSize = 0;
    if (Mouse::pressedButton != 0) {
        if (barX <= mouseX && barX + 16 > mouseX && mouseY >= barY && barY + 16 > mouseY) {
            component->scrollY -= 4;
            InterfaceList::redraw(component);
        } else if (mouseX >= barX && mouseX < barX + 16 && mouseY >= scrollbarH + barY - 16 && scrollbarH + barY > mouseY) {
            component->scrollY += 4;
            InterfaceList::redraw(component);
        } else if (mouseX >= barX - InterfaceList::scrollbarDragMargin && mouseX < barX + InterfaceList::scrollbarDragMargin + 16 && mouseY >= barY + 16 && scrollbarH + barY - 16 > mouseY) {
            thumbSize = jvm::idiv(scrollbarH * (scrollbarH - 32), scrollRange);
            if (thumbSize < 8) {
                thumbSize = 8;
            }
            jint trackRange = scrollbarH - thumbSize - 32;
            jint thumbPos = mouseY - thumbSize / 2 - barY - 16;
            component->scrollY = jvm::idiv((scrollRange - scrollbarH) * thumbPos, trackRange);
            InterfaceList::redraw(component);
            InterfaceList::scrollbarDragging = true;
        }
    }
    if (MouseWheel::wheelRotation == 0) {
        return;
    }
    thumbSize = component->width;
    if (barX - thumbSize <= mouseX && barY <= mouseY && mouseX < barX + 16 && scrollbarH + barY >= mouseY) {
        component->scrollY += MouseWheel::wheelRotation * 45;
        InterfaceList::redraw(component);
    }
}

// client!hh.a (II)V
void InterfaceList::updateAnimations(jint interfaceId) {
    if (InterfaceList::load(interfaceId)) {
        InterfaceList::updateAnimationsRecursive(-1, InterfaceList::components[interfaceId]);
    }
}

// client!jd.a (II[Lclient!be;)V
void InterfaceList::updateAnimationsRecursive(jint overlayerId, jvm::JArray<jvm::Ref<Component> > children) {
    for (jint i = 0; i < children.length(); i++) {
        jvm::Ref<Component> child = children[i];
        if (child != nullptr && child->overlayer == overlayerId && (!child->if3 || !InterfaceList::isHidden(child))) {
            if (child->type == 0) {
                if (!child->if3 && InterfaceList::isHidden(child) && child != InterfaceList::hoveredComponent) {
                    continue;
                }
                InterfaceList::updateAnimationsRecursive(child->id, children);
                if (child->createdComponents != nullptr) {
                    InterfaceList::updateAnimationsRecursive(child->id, child->createdComponents);
                }
                jvm::Ref<ComponentPointer> ptr = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->get((jlong)child->id));
                if (ptr != nullptr) {
                    InterfaceList::updateAnimations(ptr->interfaceId);
                }
            }
            if (child->type == 6) {
                jint seqId = 0;
                if ((child->modelSeqId != -1) || (child->activeModelSeqId != -1)) {
                    jboolean active = Cs1ScriptRunner::isTrue(child);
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
                                InterfaceList::redraw(child);
                            }
                        }
                    }
                }
                if (child->modelRotationSpeed != 0 && !child->if3) {
                    jint xSpeed = child->modelRotationSpeed >> 16;
                    jint xDelta = xSpeed * Protocol::sceneDelta;
                    seqId = (child->modelRotationSpeed << 16) >> 16;
                    child->modelXAngle = (xDelta + child->modelXAngle) & 0x7FF;
                    seqId *= Protocol::sceneDelta;
                    child->modelYAngle = (child->modelYAngle + seqId) & 0x7FF;
                    InterfaceList::redraw(child);
                }
            }
        }
    }
}

// client!gg.c (II)V
void InterfaceList::setCursor(jint cursorId) {
    if (!Preferences::cursorsEnabled) {
        cursorId = -1;
    }
    if (cursorId == InterfaceList::currentCursorId) {
        return;
    }
    if (cursorId != -1) {
        jvm::Ref<CursorType> cursorType = CursorTypeList::get(cursorId);
        jvm::Ref<SoftwareSprite> sprite = cursorType->getSprite();
        if (sprite == nullptr) {
            cursorId = -1;
        } else {
            [&]() -> jvm::Ref<PrivilegedRequest> { jvm::Ref<SignLink> seq1 = GameShell::signLink; jvm::JArray<jint> seq2 = sprite->toFullImage(); return seq1->setCursor(seq2, sprite->innerWidth, GameShell::canvas, jvm::jnew<jext::java_awt_Point>(cursorType->hotSpotX, cursorType->hotSpotY), sprite->innerHeight); }();
            InterfaceList::currentCursorId = cursorId;
        }
    }
    if (cursorId == -1 && InterfaceList::currentCursorId != -1) {
        GameShell::signLink->setCursor(nullptr, -1, GameShell::canvas, jvm::jnew<jext::java_awt_Point>(), -1);
        InterfaceList::currentCursorId = -1;
    }
}

// static initializers, in Java's textual order
void InterfaceList::clinit() {
    lowPriorityRequests = jvm::jnew<LinkedList>();
    rectangleRedraw = jvm::JArray<jboolean>(100);
    keyChars = jvm::JArray<jint>(128);
    keyCodes = jvm::JArray<jint>(128);
    properties = jvm::jnew<HashTable>(512);
    rectangleX = jvm::JArray<jint>(100);
    rectangleY = jvm::JArray<jint>(100);
    rectangleWidth = jvm::JArray<jint>(100);
    rectangleHeight = jvm::JArray<jint>(100);
    rectangleDirty = jvm::JArray<jboolean>(100);
    HIDDEN_OPTION_PREFIX = JagString::parse(jvm::String("Hidden)2"));
    mediumPriorityRequests = jvm::jnew<LinkedList>();
    highPriorityRequests = jvm::jnew<LinkedList>();
    rectangleDirtySnapshot = jvm::JArray<jboolean>(100);
    openInterfaces = jvm::jnew<HashTable>(8);
}


} // namespace rt4
