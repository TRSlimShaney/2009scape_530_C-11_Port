#include "rt4/MiniMenu.h"

#include <algorithm>

#include "rt4/ArrayUtils.h"
#include "rt4/Buffer.h"
#include "rt4/Camera.h"
#include "rt4/Chat.h"
#include "rt4/Cheat.h"
#include "rt4/ClientProt.h"
#include "rt4/Component.h"
#include "rt4/Cross.h"
#include "rt4/Cs1ScriptRunner.h"
#include "rt4/Font.h"
#include "rt4/Fonts.h"
#include "rt4/GlAlphaSprite.h"
#include "rt4/GlRaster.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlSprite.h"
#include "rt4/HookRequest.h"
#include "rt4/IndexedSprite.h"
#include "rt4/InterfaceList.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/Keyboard.h"
#include "rt4/LinkedList.h"
#include "rt4/LocType.h"
#include "rt4/LocTypeList.h"
#include "rt4/LocalizedText.h"
#include "rt4/LoginManager.h"
#include "rt4/MiniMap.h"
#include "rt4/Model.h"
#include "rt4/Mouse.h"
#include "rt4/Node.h"
#include "rt4/Npc.h"
#include "rt4/NpcList.h"
#include "rt4/NpcType.h"
#include "rt4/ObjStack.h"
#include "rt4/ObjStackNode.h"
#include "rt4/ObjType.h"
#include "rt4/ObjTypeList.h"
#include "rt4/Packet.h"
#include "rt4/ParamType.h"
#include "rt4/ParamTypeList.h"
#include "rt4/PathFinder.h"
#include "rt4/PathingEntity.h"
#include "rt4/Player.h"
#include "rt4/PlayerList.h"
#include "rt4/Protocol.h"
#include "rt4/Rasteriser.h"
#include "rt4/SceneGraph.h"
#include "rt4/ScriptRunner.h"
#include "rt4/ServerActiveProperties.h"
#include "rt4/SoftwareAlphaSprite.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/SoftwareSprite.h"
#include "rt4/Sprite.h"
#include "rt4/Sprites.h"
#include "rt4/VarpDomain.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<JagString> MiniMenu::COLOR_GREEN;
jvm::Ref<JagString> MiniMenu::ARROW_ORANGE;
jvm::JArray<jvm::Ref<JagString> > MiniMenu::ops;
jvm::JArray<jvm::Ref<JagString> > MiniMenu::opBases;
jvm::JArray<int16_t> MiniMenu::actions;
jvm::JArray<int> MiniMenu::cursors;
jvm::JArray<int64_t> MiniMenu::keys;
jvm::JArray<int> MiniMenu::intArgs1;
jvm::JArray<int> MiniMenu::intArgs2;
jvm::Ref<JagString> MiniMenu::COLOR_RED;
jvm::Ref<JagString> MiniMenu::COLOR_LIGHT_RED;
jvm::Ref<JagString> MiniMenu::COLOR_ORANGE;
jvm::Ref<JagString> MiniMenu::COLOR_LIGHT_ORANGE;
jvm::Ref<JagString> MiniMenu::COLOR_LIGHT_GREEN;
jvm::Ref<JagString> MiniMenu::COLOR_YELLOW_GREEN;
jvm::Ref<JagString> MiniMenu::COLOR_YELLOW;
jvm::Ref<JagString> MiniMenu::COLOR_BRIGHT_GREEN;
constexpr bool MiniMenu::DEBUG_OPS;
jvm::Ref<JagString> MiniMenu::ARROW_SUFFIX;
jvm::Ref<JagString> MiniMenu::MORE_OPTIONS_PREFIX;
jvm::Ref<JagString> MiniMenu::COLON_SEPARATOR;
jvm::Ref<JagString> MiniMenu::ARROW_YELLOW;
jvm::Ref<JagString> MiniMenu::ARROW_PLAIN;
jvm::Ref<JagString> MiniMenu::COLOR_ITEM_ORANGE;
jvm::Ref<JagString> MiniMenu::CLOSE_PARENTHESIS;
jvm::Ref<JagString> MiniMenu::PLUS;
jvm::Ref<JagString> MiniMenu::OPEN_PARENTHESIS;
jvm::Ref<JagString> MiniMenu::COLOR_WHITE;
jvm::Ref<JagString> MiniMenu::ARROW_CYAN;
jvm::Ref<JagString> MiniMenu::QUANTITY_SEPARATOR;
jvm::Ref<JagString> MiniMenu::NULL_;
jvm::Ref<JagString> MiniMenu::ARROW_WHITE;
jvm::Ref<JagString> MiniMenu::COLOR_CYAN;
jvm::Ref<JagString> MiniMenu::NULL_TEXT;
jvm::JArray<int> MiniMenu::tooltipBounds;
jvm::JArray<int16_t> MiniMenu::PLAYER_OPTION_ACTION_CODES;
jvm::Ref<JagString> MiniMenu::selectedObjText;
jvm::Ref<JagString> MiniMenu::targetVerb;
int MiniMenu::size = 0;
jvm::Ref<Component> MiniMenu::pressedInventoryComponent;
jvm::Ref<JagString> MiniMenu::targetOpBase;
int MiniMenu::itemTargetMode = 0;
int MiniMenu::targetMask;
int MiniMenu::selectedObjId;
int MiniMenu::targetChildId = -1;
int MiniMenu::itemInteractionTick = 0;
int MiniMenu::targetInterfaceId;
bool MiniMenu::walkPending = false;
int MiniMenu::walkDestPlane = 0;
int MiniMenu::walkDestTileX = 0;
int MiniMenu::walkDestTileY = 0;
int MiniMenu::clickTileX = -1;
int MiniMenu::clickTileY = -1;
int MiniMenu::clickOffsetY;
int MiniMenu::targetCursorId;
int MiniMenu::pressedSlotIndex = 0;
jvm::Ref<JagString> MiniMenu::walkText;
int MiniMenu::minimapWalkState = 0;
int MiniMenu::pickResultCount = 0;
int MiniMenu::defaultCursorId = -1;
int MiniMenu::selectedObjSlot;
int MiniMenu::targetParamId;
bool MiniMenu::isTargeting = false;
int MiniMenu::clickedInventoryIndex = 0;
int MiniMenu::gregorianDateSeed;
int MiniMenu::clickProcessingState = 0;
constexpr int MiniMenu::WALK_HERE;
constexpr int MiniMenu::NPC_ACTION_1;
constexpr int MiniMenu::NPC_ACTION_2;
constexpr int MiniMenu::NPC_ACTION_3;
constexpr int MiniMenu::NPC_ACTION_4;
constexpr int MiniMenu::NPC_ACTION_5;
constexpr int MiniMenu::NPC_EXAMINE;
constexpr int MiniMenu::PLAYER_ACTION_1;
constexpr int MiniMenu::PLAYER_ACTION_BLOCK;
constexpr int MiniMenu::PLAYER_ACTION_TRADE;
constexpr int MiniMenu::PLAYER_REQ_ASSIST_ACTION;
constexpr int MiniMenu::PLAYER_FOLLOW_ACTION;
constexpr int MiniMenu::PLAYER_ACTION_5;
constexpr int MiniMenu::OBJ_ACTION_1;
constexpr int MiniMenu::OBJ_EQUIP_ACTION;
constexpr int MiniMenu::OBJ_ACTION_4;
constexpr int MiniMenu::OBJ_OPERATE_ACTION;
constexpr int MiniMenu::OBJ_ACTION_5;
constexpr int MiniMenu::OBJ_EXAMINE;
constexpr int MiniMenu::OBJ_PLAYER_ACTION;
constexpr int MiniMenu::OBJ_OBJSTACK_ACTION;
constexpr int MiniMenu::OBJ_NPC_ACTION;
constexpr int MiniMenu::OBJ_LOC_ACTION;
constexpr int MiniMenu::OBJ_OBJ_ACTION;
constexpr int MiniMenu::OBJSTACK_ACTION_1;
constexpr int MiniMenu::OBJSTACK_ACTION_2;
constexpr int MiniMenu::LOC_ACTION_1;
constexpr int MiniMenu::LOC_ACTION_2;
constexpr int MiniMenu::LOC_ACTION_3;
constexpr int MiniMenu::LOC_ACTION_4;
constexpr int MiniMenu::LOC_ACTION_5;
constexpr int MiniMenu::LOC_ACTION_EXAMINE;
constexpr int MiniMenu::COMPONENT_ACTION_CLOSE;
constexpr int MiniMenu::COMPONENT_OBJSTACK_ACTION;
constexpr int MiniMenu::OBJ_IN_COMPONENT_ACTION_4;
constexpr int MiniMenu::COMPONENT_LOC_ACTION;
constexpr int MiniMenu::LOGOUT_ACTION_2;
constexpr int MiniMenu::LOGOUT_ACTION;
constexpr int MiniMenu::OBJ_IN_COMPONENT_ACTION_1;
constexpr int MiniMenu::COMPONENT_PLAYER_ACTION;
constexpr int MiniMenu::COMPONENT_OBJ_ACTION;
constexpr int MiniMenu::COMPONENT_NPC_ACTION;
constexpr int MiniMenu::OBJ_EXAMINE_IN_COMPONENT;
constexpr int MiniMenu::UNKNOWN_13;
constexpr int MiniMenu::UNKNOWN_22;
constexpr int MiniMenu::UNKNOWN_48;
constexpr int MiniMenu::UNKNOWN_12;
constexpr int MiniMenu::UNKNOWN_36;
constexpr int MiniMenu::UNKNOWN_6;
constexpr int MiniMenu::UNKNOWN_24;
constexpr int MiniMenu::UNKNOWN_7;
constexpr int MiniMenu::UNKNOWN_8;
constexpr int MiniMenu::UNKNOWN_11;
constexpr int MiniMenu::UNKNOWN_32;
constexpr int MiniMenu::UNKNOWN_21;
constexpr int MiniMenu::UNKNOWN_9;
constexpr int MiniMenu::UNKNOWN_1003;
constexpr int MiniMenu::UNKNOWN_41;
constexpr int MiniMenu::UNKNOWN_10;
constexpr int MiniMenu::UNKNOWN_44;

MiniMenu::MiniMenu() {
}

MiniMenu::~MiniMenu() {
}

void MiniMenu::addComponentEntries(int mouseY, int mouseX, jvm::Ref<Component> component) {
    if (component->buttonType == 1) {
        add(-1, INT64_C(0), JagString::EMPTY, 0, (int16_t)8, component->option, component->id);
    }
    jvm::Ref<JagString> verb;
    if (component->buttonType == 2 && !isTargeting) {
        verb = MiniMap::getTargetVerb(component);
        if (verb != nullptr) {
            add(-1, INT64_C(0), JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{COLOR_GREEN, component->optionSuffix}), -1, (int16_t)32, verb, component->id);
        }
    }
    if (component->buttonType == 3) {
        add(-1, INT64_C(0), JagString::EMPTY, 0, (int16_t)28, LocalizedText::CLOSE, component->id);
    }
    if (component->buttonType == 4) {
        add(-1, INT64_C(0), JagString::EMPTY, 0, (int16_t)59, component->option, component->id);
    }
    if (component->buttonType == 5) {
        add(-1, INT64_C(0), JagString::EMPTY, 0, (int16_t)51, component->option, component->id);
    }
    if (component->buttonType == 6 && Cs1ScriptRunner::pleaseWaitComponent == nullptr) {
        add(-1, INT64_C(0), JagString::EMPTY, -1, (int16_t)41, component->option, component->id);
    }
    int row = 0;
    int slotIndex = 0;
    if (component->type == 2) {
        slotIndex = 0;
        for (row = 0; row < component->baseHeight; row++) {
            for (int col = 0; col < component->baseWidth; col++) {
                int slotX = (component->invMarginX + 32) * col;
                int slotY = (component->invMarginY + 32) * row;
                if (slotIndex < 20) {
                    slotY += component->invOffsetY[slotIndex];
                    slotX += component->invOffsetX[slotIndex];
                }
                if (mouseX >= slotX && slotY <= mouseY && slotX + 32 > mouseX && slotY + 32 > mouseY) {
                    InterfaceList::mouseOverInventoryInterface = component;
                    clickedInventoryIndex = slotIndex;
                    if (component->objTypes[slotIndex] > 0) {
                        jvm::Ref<ServerActiveProperties> serverProps = InterfaceList::getServerActiveProperties(component);
                        jvm::Ref<ObjType> objType = ObjTypeList::get(component->objTypes[slotIndex] - 1);
                        if (itemTargetMode == 1 && serverProps->isObjOpsEnabled()) {
                            if ((MiniMap::selectedComponentId != component->id) || (selectedObjSlot != slotIndex)) {
                                add(-1, (int64_t)objType->id, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{selectedObjText, ARROW_ORANGE, objType->name}), slotIndex, (int16_t)40, LocalizedText::USE, component->id);
                            }
                        } else if (isTargeting && serverProps->isObjOpsEnabled()) {
                            jvm::Ref<ParamType> paramType = targetParamId == -1 ? jvm::Ref<ParamType>() : ParamTypeList::get(targetParamId);
                            if ((targetMask & 0x10) != 0 && ((paramType == nullptr) || (objType->getParam(paramType->defaultInt, targetParamId) != paramType->defaultInt))) {
                                add(targetCursorId, (int64_t)objType->id, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{targetOpBase, ARROW_ORANGE, objType->name}), slotIndex, (int16_t)3, targetVerb, component->id);
                            }
                        } else {
                            jvm::JArray<jvm::Ref<JagString> > options = objType->iops;
                            if (DEBUG_OPS) {
                                options = annotateOps(options);
                            }
                            int i = 0;
                            int8_t actionId = 0;
                            if (serverProps->isObjOpsEnabled()) {
                                for (i = 4; i >= 3; i--) {
                                    if (options != nullptr && options[i] != nullptr) {
                                        if (i == 3) {
                                            actionId = (int8_t)35;
                                        } else {
                                            actionId = (int8_t)58;
                                        }
                                        add(-1, (int64_t)objType->id, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{COLOR_ITEM_ORANGE, objType->name}), slotIndex, (int16_t)actionId, options[i], component->id);
                                    }
                                }
                            }
                            if (serverProps->isObjUseEnabled()) {
                                add(MiniMap::useCursor, (int64_t)objType->id, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{COLOR_ITEM_ORANGE, objType->name}), slotIndex, (int16_t)22, LocalizedText::USE, component->id);
                            }
                            if (serverProps->isObjOpsEnabled() && options != nullptr) {
                                for (i = 2; i >= 0; i--) {
                                    if (options[i] != nullptr) {
                                        actionId = (int8_t)0;
                                        if (i == 0) {
                                            actionId = (int8_t)47;
                                        }
                                        if (i == 1) {
                                            actionId = (int8_t)5;
                                        }
                                        if (i == 2) {
                                            actionId = (int8_t)43;
                                        }
                                        add(-1, (int64_t)objType->id, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{COLOR_ITEM_ORANGE, objType->name}), slotIndex, (int16_t)actionId, options[i], component->id);
                                    }
                                }
                            }
                            options = component->invOptions;
                            if (DEBUG_OPS) {
                                options = annotateOps(options);
                            }
                            if (options != nullptr) {
                                for (i = 4; i >= 0; i--) {
                                    if (options[i] != nullptr) {
                                        actionId = (int8_t)0;
                                        if (i == 0) {
                                            actionId = (int8_t)25;
                                        }
                                        if (i == 1) {
                                            actionId = (int8_t)23;
                                        }
                                        if (i == 2) {
                                            actionId = (int8_t)48;
                                        }
                                        if (i == 3) {
                                            actionId = (int8_t)7;
                                        }
                                        if (i == 4) {
                                            actionId = (int8_t)13;
                                        }
                                        add(-1, (int64_t)objType->id, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{COLOR_ITEM_ORANGE, objType->name}), slotIndex, (int16_t)actionId, options[i], component->id);
                                    }
                                }
                            }
                            add(MiniMap::examineCursor, (int64_t)objType->id, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{COLOR_ITEM_ORANGE, objType->name}), slotIndex, (int16_t)1006, LocalizedText::EXAMINE, component->id);
                        }
                    }
                }
                slotIndex++;
            }
        }
    }
    if (!component->if3) {
        return;
    }
    if (!isTargeting) {
        for (slotIndex = 9; slotIndex >= 5; slotIndex--) {
            jvm::Ref<JagString> opText = InterfaceList::getOp(component, slotIndex);
            if (opText != nullptr) {
                add(getOpCursor(slotIndex, component), (int64_t)(slotIndex + 1), component->optionBase, component->createdComponentId, (int16_t)1003, opText, component->id);
            }
        }
        verb = MiniMap::getTargetVerb(component);
        if (verb != nullptr) {
            add(-1, INT64_C(0), component->optionBase, component->createdComponentId, (int16_t)32, verb, component->id);
        }
        for (row = 4; row >= 0; row--) {
            jvm::Ref<JagString> opText = InterfaceList::getOp(component, row);
            if (opText != nullptr) {
                add(getOpCursor(row, component), (int64_t)(row + 1), component->optionBase, component->createdComponentId, (int16_t)9, opText, component->id);
            }
        }
        if (InterfaceList::getServerActiveProperties(component)->isResumePauseButtonEnabled()) {
            add(-1, INT64_C(0), JagString::EMPTY, component->createdComponentId, (int16_t)41, LocalizedText::CONTINUE, component->id);
        }
    } else if (InterfaceList::getServerActiveProperties(component)->isUseTarget() && (targetMask & 0x20) != 0) {
        add(targetCursorId, INT64_C(0), JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{targetOpBase, ARROW_PLAIN, component->optionBase}), component->createdComponentId, (int16_t)12, targetVerb, component->id);
    }
}

void MiniMenu::add(int cursor, int64_t key, jvm::Ref<JagString> opName, int intArg1, int16_t action, jvm::Ref<JagString> op, int intArg2) {
    if (Cs1ScriptRunner::isMenuOpen || (size >= 500)) {
        return;
    }
    ops[size] = op;
    opBases[size] = opName;
    cursors[size] = cursor == -1 ? defaultCursorId : cursor;
    actions[size] = action;
    keys[size] = key;
    intArgs1[size] = intArg1;
    intArgs2[size] = intArg2;
    (void)0;
    size++;
}

void MiniMenu::sort() {
    bool sorted = false;
    while (!sorted) {
        sorted = true;
        for (int i = 0; i < size - 1; i++) {
            if ((actions[i] < 1000 && MiniMenu::actions[i + 1] > 1000) || (actions[i] > 7000 && MiniMenu::actions[i + 1] > actions[i])) {
                jvm::Ref<JagString> swapOpBase = opBases[i];
                sorted = false;
                opBases[i] = opBases[i + 1];
                opBases[i + 1] = swapOpBase;
                jvm::Ref<JagString> swapOp = ops[i];
                ops[i] = ops[i + 1];
                ops[i + 1] = swapOp;
                int swapIntArg1 = intArgs1[i];
                intArgs1[i] = intArgs1[i + 1];
                intArgs1[i + 1] = swapIntArg1;
                int swapIntArg2 = intArgs2[i];
                intArgs2[i] = intArgs2[i + 1];
                intArgs2[i + 1] = swapIntArg2;
                int swapCursor = cursors[i];
                cursors[i] = cursors[i + 1];
                cursors[i + 1] = swapCursor;
                int16_t swapAction = actions[i];
                actions[i] = actions[i + 1];
                actions[i + 1] = swapAction;
                int64_t swapKey = keys[i];
                keys[i] = keys[i + 1];
                keys[i + 1] = swapKey;
            }
        }
    }
}

void MiniMenu::remove(int i) {
    size--;
    if (size == i) {
        return;
    }
    ArrayUtils::copy(jvm::CovariantArray<JagString>(ops), i + 1, jvm::CovariantArray<JagString>(ops), i, size - i);
    ArrayUtils::copy(jvm::CovariantArray<JagString>(opBases), i + 1, jvm::CovariantArray<JagString>(opBases), i, size - i);
    ArrayUtils::copy(cursors, i + 1, cursors, i, size - i);
    ArrayUtils::copy(actions, i + 1, actions, i, size - i);
    ArrayUtils::copy(keys, i + 1, keys, i, size - i);
    ArrayUtils::copy(intArgs1, i + 1, intArgs1, i, size - i);
    ArrayUtils::copy(intArgs2, i + 1, intArgs2, i, size - i);
}

jvm::Ref<JagString> MiniMenu::getOp(int i) {
    try {
        return opBases[i]->length() > 0 ? JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{ops[i], LocalizedText::MINISEPARATOR, opBases[i]}) : ops[i];
    } catch (const jvm::NullPointerException&) {
        int ui = 4;
        return JagString::EMPTY;
    }
}

void MiniMenu::doAction(int actionIndex) {
    if (actionIndex < 0) {
        return;
    }
    int menuArg1 = intArgs1[actionIndex];
    int menuArg2 = intArgs2[actionIndex];
    int actionCode = (int)actions[actionIndex];
    if (actionCode >= 2000) {
        actionCode -= 2000;
    }
    int64_t key = keys[actionIndex];
    int keyInt = (int)keys[actionIndex];
    jvm::Ref<Player> player;
    if (actionCode == PLAYER_FOLLOW_ACTION) {
        player = PlayerList::players[keyInt];
        if (player != nullptr) {
            PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, player->movementQueueX[0], 1, 0, 2, player->movementQueueY[0], PlayerList::self->movementQueueX[0]);
            Cross::type = 2;
            Cross::milliseconds = 0;
            Cross::x = Mouse::clickX;
            Cross::y = Mouse::clickY;
            Protocol::outboundBuffer->p1isaac(71);
            Protocol::outboundBuffer->ip2add(keyInt);
        }
    }
    if (actionCode == LOC_ACTION_4) {
        PathFinder::findPathToLoc(key, menuArg2, menuArg1);
        Protocol::outboundBuffer->p1isaac(247);
        Protocol::outboundBuffer->ip2(Camera::originY + menuArg2);
        Protocol::outboundBuffer->ip2add(menuArg1 + Camera::originX);
        Protocol::outboundBuffer->p2(2147483647 & (int)(jvm::lushr(key, 32)));
    }
    if (actionCode == OBJ_OBJ_ACTION) {
        Protocol::outboundBuffer->p1isaac(27);
        Protocol::outboundBuffer->p2(selectedObjSlot);
        Protocol::outboundBuffer->ip4(menuArg2);
        Protocol::outboundBuffer->ip2(menuArg1);
        Protocol::outboundBuffer->ip4(MiniMap::selectedComponentId);
        Protocol::outboundBuffer->ip2add(selectedObjId);
        Protocol::outboundBuffer->ip2add(keyInt);
        itemInteractionTick = 0;
        pressedInventoryComponent = InterfaceList::getComponent(menuArg2);
        pressedSlotIndex = menuArg1;
    }
    jvm::Ref<Npc> npc;
    if (actionCode == NPC_ACTION_4) {
        npc = NpcList::npcs[keyInt];
        if (npc != nullptr) {
            PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, npc->movementQueueX[0], 1, 0, 2, npc->movementQueueY[0], PlayerList::self->movementQueueX[0]);
            Cross::x = Mouse::clickX;
            Cross::type = 2;
            Cross::milliseconds = 0;
            Cross::y = Mouse::clickY;
            Protocol::outboundBuffer->p1isaac(30);
            Protocol::outboundBuffer->p2(keyInt);
        }
    }
    if (actionCode == NPC_ACTION_1) {
        npc = NpcList::npcs[keyInt];
        if (npc != nullptr) {
            PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, npc->movementQueueX[0], 1, 0, 2, npc->movementQueueY[0], PlayerList::self->movementQueueX[0]);
            Cross::x = Mouse::clickX;
            Cross::milliseconds = 0;
            Cross::type = 2;
            Cross::y = Mouse::clickY;
            Protocol::outboundBuffer->p1isaac(78);
            Protocol::outboundBuffer->ip2(keyInt);
        }
    }
    if (actionCode == UNKNOWN_44) {
        player = PlayerList::players[keyInt];
        if (player != nullptr) {
            PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, player->movementQueueX[0], 1, 0, 2, player->movementQueueY[0], PlayerList::self->movementQueueX[0]);
            Cross::x = Mouse::clickX;
            Cross::type = 2;
            Cross::y = Mouse::clickY;
            Cross::milliseconds = 0;
            Protocol::outboundBuffer->p1isaac(133);
            Protocol::outboundBuffer->ip2(keyInt);
        }
    }
    if (actionCode == OBJ_ACTION_5) {
        Protocol::outboundBuffer->p1isaac(135);
        Protocol::outboundBuffer->p2add(keyInt);
        Protocol::outboundBuffer->p2add(menuArg1);
        Protocol::outboundBuffer->mp4(menuArg2);
        itemInteractionTick = 0;
        pressedInventoryComponent = InterfaceList::getComponent(menuArg2);
        pressedSlotIndex = menuArg1;
    }
    if (actionCode == LOC_ACTION_1) {
        PathFinder::findPathToLoc(key, menuArg2, menuArg1);
        Protocol::outboundBuffer->p1isaac(254);
        Protocol::outboundBuffer->ip2(menuArg1 + Camera::originX);
        Protocol::outboundBuffer->p2add((int)(jvm::lushr(key, 32)) & 2147483647);
        Protocol::outboundBuffer->p2(menuArg2 + Camera::originY);
    }
    if (actionCode == COMPONENT_ACTION_CLOSE) {
        ClientProt::closeWidget();
    }
    if (actionCode == COMPONENT_NPC_ACTION) {
        npc = NpcList::npcs[keyInt];
        if (npc != nullptr) {
            PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, npc->movementQueueX[0], 1, 0, 2, npc->movementQueueY[0], PlayerList::self->movementQueueX[0]);
            Cross::x = Mouse::clickX;
            Cross::type = 2;
            Cross::milliseconds = 0;
            Cross::y = Mouse::clickY;
            Protocol::outboundBuffer->p1isaac(239);
            Protocol::outboundBuffer->ip4(targetInterfaceId);
            Protocol::outboundBuffer->p2add(targetChildId);
            Protocol::outboundBuffer->ip2add(keyInt);
        }
    }
    bool pathFound = false;
    if (actionCode == OBJSTACK_ACTION_1) {
        if (client::game == 1) {
            PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, menuArg1, 1, 0, 2, menuArg2, PlayerList::self->movementQueueX[0]);
        } else {
            pathFound = PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 0, false, 0, menuArg1, 0, 0, 2, menuArg2, PlayerList::self->movementQueueX[0]);
            if (!pathFound) {
                PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, menuArg1, 1, 0, 2, menuArg2, PlayerList::self->movementQueueX[0]);
            }
        }
        Cross::x = Mouse::clickX;
        Cross::milliseconds = 0;
        Cross::type = 2;
        Cross::y = Mouse::clickY;
        Protocol::outboundBuffer->p1isaac(66);
        Protocol::outboundBuffer->ip2(Camera::originX + menuArg1);
        Protocol::outboundBuffer->p2(keyInt);
        Protocol::outboundBuffer->ip2add(menuArg2 + Camera::originY);
    }
    if (actionCode == LOC_ACTION_5) {
        PathFinder::findPathToLoc(key, menuArg2, menuArg1);
        Protocol::outboundBuffer->p1isaac(170);
        Protocol::outboundBuffer->ip2add(2147483647 & (int)(jvm::lushr(key, 32)));
        Protocol::outboundBuffer->ip2add(menuArg1 + Camera::originX);
        Protocol::outboundBuffer->ip2add(menuArg2 + Camera::originY);
    }
    if (actionCode == OBJ_EXAMINE) {
        Cross::type = 2;
        Cross::x = Mouse::clickX;
        Cross::y = Mouse::clickY;
        Cross::milliseconds = 0;
        Protocol::outboundBuffer->p1isaac(92);
        Protocol::outboundBuffer->ip2add(keyInt);
    }
    jvm::Ref<Component> component;
    if (actionCode == OBJ_EXAMINE_IN_COMPONENT) {
        component = InterfaceList::getComponent(menuArg2);
        if ((component == nullptr) || (component->objCounts[menuArg1] < 100000)) {
            Protocol::outboundBuffer->p1isaac(92);
            Protocol::outboundBuffer->ip2add(keyInt);
        } else {
            Chat::add(JagString::EMPTY, 0, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{JagString::parseInt(component->objCounts[menuArg1]), QUANTITY_SEPARATOR, ObjTypeList::get(keyInt)->name}));
        }
        itemInteractionTick = 0;
        pressedInventoryComponent = InterfaceList::getComponent(menuArg2);
        pressedSlotIndex = menuArg1;
    }
    if (actionCode == WALK_HERE) {
        if (keyInt == 0) {
            if (false) {
                (void)0;
            }
            setWalkDestination(Player::plane, menuArg1, menuArg2);
        } else if (keyInt == 1) {
            if (LoginManager::staffModLevel > 0 && Keyboard::pressedKeys[Keyboard::KEY_CTRL] && Keyboard::pressedKeys[Keyboard::KEY_SHIFT]) {
                Cheat::teleport(Camera::originX + menuArg1, Camera::originY + menuArg2, Player::plane);
            } else if (PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 0, true, 0, menuArg1, 0, 0, 1, menuArg2, PlayerList::self->movementQueueX[0])) {
                if (false) {
                    (void)0;
                }
                Protocol::outboundBuffer->p1(InterfaceList::clickOffsetX);
                Protocol::outboundBuffer->p1(clickOffsetY);
                Protocol::outboundBuffer->p2(jvm::d2i(Camera::yawTarget));
                Protocol::outboundBuffer->p1(57);
                Protocol::outboundBuffer->p1(MiniMap::compassAngleOffset);
                Protocol::outboundBuffer->p1(MiniMap::zoomOffset);
                Protocol::outboundBuffer->p1(89);
                Protocol::outboundBuffer->p2(PlayerList::self->xFine);
                Protocol::outboundBuffer->p2(PlayerList::self->yFine);
                Protocol::outboundBuffer->p1(PathFinder::approximateDestination);
                Protocol::outboundBuffer->p1(63);
            }
        }
    }
    if (actionCode == NPC_EXAMINE) {
        Cross::milliseconds = 0;
        Cross::type = 2;
        Cross::y = Mouse::clickY;
        Cross::x = Mouse::clickX;
        npc = NpcList::npcs[keyInt];
        if (npc != nullptr) {
            jvm::Ref<NpcType> npcType = npc->type;
            if (npcType->multiNpcs != nullptr) {
                npcType = npcType->getMultiNpc();
            }
            if (npcType != nullptr) {
                Protocol::outboundBuffer->p1isaac(72);
                Protocol::outboundBuffer->p2(npcType->id);
            }
        }
    }
    if (actionCode == OBJ_ACTION_1) {
        Protocol::outboundBuffer->p1isaac(156);
        Protocol::outboundBuffer->ip2add(menuArg1);
        Protocol::outboundBuffer->p2add(keyInt);
        Protocol::outboundBuffer->ip4(menuArg2);
        itemInteractionTick = 0;
        pressedInventoryComponent = InterfaceList::getComponent(menuArg2);
        pressedSlotIndex = menuArg1;
    }
    if (actionCode == COMPONENT_OBJ_ACTION) {
        Protocol::outboundBuffer->p1isaac(253);
        Protocol::outboundBuffer->ip4(targetInterfaceId);
        Protocol::outboundBuffer->ip2add(menuArg1);
        Protocol::outboundBuffer->ip4(menuArg2);
        Protocol::outboundBuffer->p2add(keyInt);
        Protocol::outboundBuffer->ip2(targetChildId);
        itemInteractionTick = 0;
        pressedInventoryComponent = InterfaceList::getComponent(menuArg2);
        pressedSlotIndex = menuArg1;
    }
    if (actionCode == UNKNOWN_10) {
        player = PlayerList::players[keyInt];
        if (player != nullptr) {
            PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, player->movementQueueX[0], 1, 0, 2, player->movementQueueY[0], PlayerList::self->movementQueueX[0]);
            Cross::type = 2;
            Cross::y = Mouse::clickY;
            Cross::x = Mouse::clickX;
            Cross::milliseconds = 0;
            Protocol::outboundBuffer->p1isaac(4);
            Protocol::outboundBuffer->ip2(keyInt);
        }
    }
    if (actionCode == UNKNOWN_41 && Cs1ScriptRunner::pleaseWaitComponent == nullptr) {
        sendComponentClickPacket(menuArg1, menuArg2);
        Cs1ScriptRunner::pleaseWaitComponent = InterfaceList::getComponent(menuArg2, menuArg1);
        InterfaceList::redraw(Cs1ScriptRunner::pleaseWaitComponent);
    }
    if (actionCode == LOC_ACTION_3) {
        PathFinder::findPathToLoc(key, menuArg2, menuArg1);
        Protocol::outboundBuffer->p1isaac(84);
        Protocol::outboundBuffer->ip2add(2147483647 & (int)(jvm::lushr(key, 32)));
        Protocol::outboundBuffer->ip2add(Camera::originY + menuArg2);
        Protocol::outboundBuffer->ip2(menuArg1 + Camera::originX);
    }
    if (actionCode == OBJ_OPERATE_ACTION) {
        Protocol::outboundBuffer->p1isaac(206);
        Protocol::outboundBuffer->p2add(keyInt);
        Protocol::outboundBuffer->ip2(menuArg1);
        Protocol::outboundBuffer->ip4(menuArg2);
        itemInteractionTick = 0;
        pressedInventoryComponent = InterfaceList::getComponent(menuArg2);
        pressedSlotIndex = menuArg1;
    }
    if (actionCode == OBJ_LOC_ACTION && PathFinder::findPathToLoc(key, menuArg2, menuArg1)) {
        Protocol::outboundBuffer->p1isaac(134);
        Protocol::outboundBuffer->p2add(Camera::originX + menuArg1);
        Protocol::outboundBuffer->p2(selectedObjId);
        Protocol::outboundBuffer->ip2(menuArg2 + Camera::originY);
        Protocol::outboundBuffer->p2(selectedObjSlot);
        Protocol::outboundBuffer->mp4(MiniMap::selectedComponentId);
        Protocol::outboundBuffer->p2add((int)(jvm::lushr(key, 32)) & 2147483647);
    }
    if (actionCode == PLAYER_REQ_ASSIST_ACTION) {
        player = PlayerList::players[keyInt];
        if (player != nullptr) {
            PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, player->movementQueueX[0], 1, 0, 2, player->movementQueueY[0], PlayerList::self->movementQueueX[0]);
            Cross::milliseconds = 0;
            Cross::type = 2;
            Cross::y = Mouse::clickY;
            Cross::x = Mouse::clickX;
            Protocol::outboundBuffer->p1isaac(114);
            Protocol::outboundBuffer->ip2add(keyInt);
        }
    }
    if ((actionCode == UNKNOWN_9) || (actionCode == UNKNOWN_1003)) {
        ClientProt::sendButtonClick(opBases[actionIndex], menuArg1, keyInt, menuArg2);
    }
    if (actionCode == OBJ_EQUIP_ACTION) {
        Protocol::outboundBuffer->p1isaac(55);
        Protocol::outboundBuffer->ip2(keyInt);
        Protocol::outboundBuffer->p2add(menuArg1);
        Protocol::outboundBuffer->imp4(menuArg2);
        itemInteractionTick = 0;
        pressedInventoryComponent = InterfaceList::getComponent(menuArg2);
        pressedSlotIndex = menuArg1;
    }
    if (actionCode == UNKNOWN_21) {
        if (client::game == 1) {
            PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, menuArg1, 1, 0, 2, menuArg2, PlayerList::self->movementQueueX[0]);
        } else {
            pathFound = PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 0, false, 0, menuArg1, 0, 0, 2, menuArg2, PlayerList::self->movementQueueX[0]);
            if (!pathFound) {
                PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, menuArg1, 1, 0, 2, menuArg2, PlayerList::self->movementQueueX[0]);
            }
        }
        Cross::type = 2;
        Cross::x = Mouse::clickX;
        Cross::milliseconds = 0;
        Cross::y = Mouse::clickY;
        Protocol::outboundBuffer->p1isaac(228);
        Protocol::outboundBuffer->p2(keyInt);
        Protocol::outboundBuffer->ip2(Camera::originX + menuArg1);
        Protocol::outboundBuffer->ip2add(Camera::originY + menuArg2);
    }
    if (actionCode == NPC_ACTION_3) {
        npc = NpcList::npcs[keyInt];
        if (npc != nullptr) {
            PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, npc->movementQueueX[0], 1, 0, 2, npc->movementQueueY[0], PlayerList::self->movementQueueX[0]);
            Cross::type = 2;
            Cross::milliseconds = 0;
            Cross::y = Mouse::clickY;
            Cross::x = Mouse::clickX;
            Protocol::outboundBuffer->p1isaac(148);
            Protocol::outboundBuffer->p2add(keyInt);
        }
    }
    if (actionCode == UNKNOWN_32) {
        component = InterfaceList::getComponent(menuArg2, menuArg1);
        if (component != nullptr) {
            cancelTargeting();
            jvm::Ref<ServerActiveProperties> serverProps = InterfaceList::getServerActiveProperties(component);
            startTargeting(menuArg2, menuArg1, serverProps->getTargetMask(), serverProps->targetParam, component->targetCursor, component->defaultTargetCursor);
            itemTargetMode = 0;
            targetVerb = MiniMap::getTargetVerb(component);
            if (targetVerb == nullptr) {
                targetVerb = NULL_TEXT;
            }
            if (component->if3) {
                targetOpBase = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{component->optionBase, COLOR_WHITE});
            } else {
                targetOpBase = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{COLOR_GREEN, component->optionSuffix, COLOR_WHITE});
            }
        }
        return;
    }
    if (actionCode == PLAYER_ACTION_TRADE) {
        player = PlayerList::players[keyInt];
        if (player != nullptr) {
            PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, player->movementQueueX[0], 1, 0, 2, player->movementQueueY[0], PlayerList::self->movementQueueX[0]);
            Cross::y = Mouse::clickY;
            Cross::milliseconds = 0;
            Cross::type = 2;
            Cross::x = Mouse::clickX;
            Protocol::outboundBuffer->p1isaac(180);
            Protocol::outboundBuffer->ip2add(keyInt);
        }
    }
    if (actionCode == OBJ_ACTION_4) {
        Protocol::outboundBuffer->p1isaac(161);
        Protocol::outboundBuffer->ip4(menuArg2);
        Protocol::outboundBuffer->ip2add(keyInt);
        Protocol::outboundBuffer->ip2add(menuArg1);
        itemInteractionTick = 0;
        pressedInventoryComponent = InterfaceList::getComponent(menuArg2);
        pressedSlotIndex = menuArg1;
    }
    if (actionCode == COMPONENT_PLAYER_ACTION) {
        player = PlayerList::players[keyInt];
        if (player != nullptr) {
            PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, player->movementQueueX[0], 1, 0, 2, player->movementQueueY[0], PlayerList::self->movementQueueX[0]);
            Cross::milliseconds = 0;
            Cross::type = 2;
            Cross::x = Mouse::clickX;
            Cross::y = Mouse::clickY;
            Protocol::outboundBuffer->p1isaac(195);
            Protocol::outboundBuffer->p2add(targetChildId);
            Protocol::outboundBuffer->ip4(targetInterfaceId);
            Protocol::outboundBuffer->ip2add(keyInt);
        }
    }
    if (actionCode == PLAYER_ACTION_BLOCK) {
        if (client::game == 1) {
            PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, menuArg1, 1, 0, 2, menuArg2, PlayerList::self->movementQueueX[0]);
        } else {
            pathFound = PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 0, false, 0, menuArg1, 0, 0, 2, menuArg2, PlayerList::self->movementQueueX[0]);
            if (!pathFound) {
                PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, menuArg1, 1, 0, 2, menuArg2, PlayerList::self->movementQueueX[0]);
            }
        }
        Cross::x = Mouse::clickX;
        Cross::type = 2;
        Cross::y = Mouse::clickY;
        Cross::milliseconds = 0;
        Protocol::outboundBuffer->p1isaac(109);
        Protocol::outboundBuffer->ip2(menuArg2 + Camera::originY);
        Protocol::outboundBuffer->p2(menuArg1 + Camera::originX);
        Protocol::outboundBuffer->ip2add(keyInt);
    }
    if (actionCode == OBJ_IN_COMPONENT_ACTION_1) {
        Protocol::outboundBuffer->p1isaac(81);
        Protocol::outboundBuffer->p2add(menuArg1);
        Protocol::outboundBuffer->p2(keyInt);
        Protocol::outboundBuffer->imp4(menuArg2);
        itemInteractionTick = 0;
        pressedInventoryComponent = InterfaceList::getComponent(menuArg2);
        pressedSlotIndex = menuArg1;
    }
    if (actionCode == NPC_ACTION_5) {
        npc = NpcList::npcs[keyInt];
        if (npc != nullptr) {
            PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, npc->movementQueueX[0], 1, 0, 2, npc->movementQueueY[0], PlayerList::self->movementQueueX[0]);
            Cross::y = Mouse::clickY;
            Cross::type = 2;
            Cross::x = Mouse::clickX;
            Cross::milliseconds = 0;
            Protocol::outboundBuffer->p1isaac(218);
            Protocol::outboundBuffer->ip2(keyInt);
        }
    }
    int varpIndex = 0;
    if (actionCode == LOGOUT_ACTION) {
        Protocol::outboundBuffer->p1isaac(10);
        Protocol::outboundBuffer->p4(menuArg2);
        component = InterfaceList::getComponent(menuArg2);
        if (component->cs1Scripts != nullptr && component->cs1Scripts[0][0] == 5) {
            varpIndex = component->cs1Scripts[0][1];
            if (VarpDomain::activeVarps[varpIndex] != component->cs1ComparisonOperands[0]) {
                VarpDomain::activeVarps[varpIndex] = component->cs1ComparisonOperands[0];
                VarpDomain::refreshMagicVarp(varpIndex);
            }
        }
    }
    if (actionCode == OBJ_NPC_ACTION) {
        npc = NpcList::npcs[keyInt];
        if (npc != nullptr) {
            PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, npc->movementQueueX[0], 1, 0, 2, npc->movementQueueY[0], PlayerList::self->movementQueueX[0]);
            Cross::type = 2;
            Cross::milliseconds = 0;
            Cross::y = Mouse::clickY;
            Cross::x = Mouse::clickX;
            Protocol::outboundBuffer->p1isaac(115);
            Protocol::outboundBuffer->mp4(MiniMap::selectedComponentId);
            Protocol::outboundBuffer->ip2(selectedObjSlot);
            Protocol::outboundBuffer->ip2(keyInt);
            Protocol::outboundBuffer->ip2add(selectedObjId);
        }
    }
    if (actionCode == LOGOUT_ACTION_2) {
        Protocol::outboundBuffer->p1isaac(10);
        Protocol::outboundBuffer->p4(menuArg2);
        component = InterfaceList::getComponent(menuArg2);
        if (component->cs1Scripts != nullptr && component->cs1Scripts[0][0] == 5) {
            varpIndex = component->cs1Scripts[0][1];
            VarpDomain::activeVarps[varpIndex] = 1 - VarpDomain::activeVarps[varpIndex];
            VarpDomain::refreshMagicVarp(varpIndex);
        }
    }
    if (actionCode == OBJ_OBJSTACK_ACTION) {
        pathFound = PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 0, false, 0, menuArg1, 0, 0, 2, menuArg2, PlayerList::self->movementQueueX[0]);
        if (!pathFound) {
            PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, menuArg1, 1, 0, 2, menuArg2, PlayerList::self->movementQueueX[0]);
        }
        Cross::x = Mouse::clickX;
        Cross::milliseconds = 0;
        Cross::y = Mouse::clickY;
        Cross::type = 2;
        Protocol::outboundBuffer->p1isaac(101);
        Protocol::outboundBuffer->ip2add(menuArg1 + Camera::originX);
        Protocol::outboundBuffer->ip2(selectedObjSlot);
        Protocol::outboundBuffer->ip2(selectedObjId);
        Protocol::outboundBuffer->ip2(keyInt);
        Protocol::outboundBuffer->ip2add(Camera::originY + menuArg2);
        Protocol::outboundBuffer->mp4(MiniMap::selectedComponentId);
    }
    if (actionCode == LOC_ACTION_EXAMINE) {
        Cross::milliseconds = 0;
        Cross::x = Mouse::clickX;
        Cross::type = 2;
        Cross::y = Mouse::clickY;
        Protocol::outboundBuffer->p1isaac(94);
        Protocol::outboundBuffer->ip2add(keyInt);
    }
    if (actionCode == UNKNOWN_11) {
        if (keyInt == 0) {
            minimapWalkState = 1;
            setWalkDestination(Player::plane, menuArg1, menuArg2);
        } else if (keyInt == 1) {
            Protocol::outboundBuffer->p1isaac(131);
            Protocol::outboundBuffer->mp4(targetInterfaceId);
            Protocol::outboundBuffer->p2add(Camera::originX + menuArg1);
            Protocol::outboundBuffer->ip2add(targetChildId);
            Protocol::outboundBuffer->p2add(menuArg2 + Camera::originY);
        }
    }
    if (actionCode == UNKNOWN_8) {
        component = InterfaceList::getComponent(menuArg2);
        bool shouldSend = true;
        if (component->clientCode > 0) {
            shouldSend = handleSpecialButtonAction(component);
        }
        if (shouldSend) {
            Protocol::outboundBuffer->p1isaac(10);
            Protocol::outboundBuffer->p4(menuArg2);
        }
    }
    if (actionCode == OBJ_PLAYER_ACTION) {
        player = PlayerList::players[keyInt];
        if (player != nullptr) {
            PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, player->movementQueueX[0], 1, 0, 2, player->movementQueueY[0], PlayerList::self->movementQueueX[0]);
            Cross::milliseconds = 0;
            Cross::y = Mouse::clickY;
            Cross::type = 2;
            Cross::x = Mouse::clickX;
            Protocol::outboundBuffer->p1isaac(248);
            Protocol::outboundBuffer->ip2add(keyInt);
            Protocol::outboundBuffer->p2(selectedObjId);
            Protocol::outboundBuffer->p2(selectedObjSlot);
            Protocol::outboundBuffer->mp4(MiniMap::selectedComponentId);
        }
    }
    if (actionCode == UNKNOWN_7) {
        Protocol::outboundBuffer->p1isaac(85);
        Protocol::outboundBuffer->imp4(menuArg2);
        Protocol::outboundBuffer->p2(menuArg1);
        Protocol::outboundBuffer->p2add(keyInt);
        itemInteractionTick = 0;
        pressedInventoryComponent = InterfaceList::getComponent(menuArg2);
        pressedSlotIndex = menuArg1;
    }
    if (actionCode == UNKNOWN_24) {
        if (client::game == 1) {
            PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, menuArg1, 1, 0, 2, menuArg2, PlayerList::self->movementQueueX[0]);
        } else {
            pathFound = PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 0, false, 0, menuArg1, 0, 0, 2, menuArg2, PlayerList::self->movementQueueX[0]);
            if (!pathFound) {
                PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, menuArg1, 1, 0, 2, menuArg2, PlayerList::self->movementQueueX[0]);
            }
        }
        Cross::type = 2;
        Cross::y = Mouse::clickY;
        Cross::x = Mouse::clickX;
        Cross::milliseconds = 0;
        Protocol::outboundBuffer->p1isaac(48);
        Protocol::outboundBuffer->p2add(menuArg1 + Camera::originX);
        Protocol::outboundBuffer->ip2add(keyInt);
        Protocol::outboundBuffer->ip2(Camera::originY + menuArg2);
    }
    if (actionCode == COMPONENT_LOC_ACTION && PathFinder::findPathToLoc(key, menuArg2, menuArg1)) {
        Protocol::outboundBuffer->p1isaac(233);
        Protocol::outboundBuffer->ip2add(menuArg2 + Camera::originY);
        Protocol::outboundBuffer->p2add(Camera::originX + menuArg1);
        Protocol::outboundBuffer->ip2add(targetChildId);
        Protocol::outboundBuffer->imp4(targetInterfaceId);
        Protocol::outboundBuffer->p2add((int)(jvm::lushr(key, 32)) & 2147483647);
    }
    if (actionCode == UNKNOWN_13) {
        Protocol::outboundBuffer->p1isaac(6);
        Protocol::outboundBuffer->p4(menuArg2);
        Protocol::outboundBuffer->p2add(menuArg1);
        Protocol::outboundBuffer->ip2(keyInt);
        itemInteractionTick = 0;
        pressedInventoryComponent = InterfaceList::getComponent(menuArg2);
        pressedSlotIndex = menuArg1;
    }
    if (actionCode == PLAYER_ACTION_5) {
        player = PlayerList::players[keyInt];
        if (player != nullptr) {
            PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, player->movementQueueX[0], 1, 0, 2, player->movementQueueY[0], PlayerList::self->movementQueueX[0]);
            Cross::type = 2;
            Cross::y = Mouse::clickY;
            Cross::x = Mouse::clickX;
            Cross::milliseconds = 0;
            Protocol::outboundBuffer->p1isaac(175);
            Protocol::outboundBuffer->p2add(keyInt);
        }
    }
    if (actionCode == UNKNOWN_22) {
        cancelTargeting();
        component = InterfaceList::getComponent(menuArg2);
        MiniMap::selectedComponentId = menuArg2;
        selectedObjSlot = menuArg1;
        itemTargetMode = 1;
        selectedObjId = keyInt;
        InterfaceList::redraw(component);
        selectedObjText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{COLOR_ITEM_ORANGE, ObjTypeList::get(keyInt)->name, COLOR_WHITE});
        if (selectedObjText == nullptr) {
            selectedObjText = NULL_;
        }
        return;
    }
    if (actionCode == LOC_ACTION_2) {
        PathFinder::findPathToLoc(key, menuArg2, menuArg1);
        Protocol::outboundBuffer->p1isaac(194);
        Protocol::outboundBuffer->ip2add(menuArg2 + Camera::originY);
        Protocol::outboundBuffer->ip2(Camera::originX + menuArg1);
        Protocol::outboundBuffer->p2((int)(jvm::lushr(key, 32)) & 2147483647);
    }
    if (actionCode == UNKNOWN_48) {
        Protocol::outboundBuffer->p1isaac(154);
        Protocol::outboundBuffer->ip2(menuArg1);
        Protocol::outboundBuffer->imp4(menuArg2);
        Protocol::outboundBuffer->ip2add(keyInt);
        itemInteractionTick = 0;
        pressedInventoryComponent = InterfaceList::getComponent(menuArg2);
        pressedSlotIndex = menuArg1;
    }
    if (actionCode == PLAYER_ACTION_1) {
        player = PlayerList::players[keyInt];
        if (player != nullptr) {
            PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, player->movementQueueX[0], 1, 0, 2, player->movementQueueY[0], PlayerList::self->movementQueueX[0]);
            Cross::milliseconds = 0;
            Cross::x = Mouse::clickX;
            Cross::y = Mouse::clickY;
            Cross::type = 2;
            Protocol::outboundBuffer->p1isaac(68);
            Protocol::outboundBuffer->ip2add(keyInt);
        }
    }
    if (actionCode == OBJ_IN_COMPONENT_ACTION_4) {
        Protocol::outboundBuffer->p1isaac(153);
        Protocol::outboundBuffer->ip4(menuArg2);
        Protocol::outboundBuffer->ip2(menuArg1);
        Protocol::outboundBuffer->ip2(keyInt);
        itemInteractionTick = 0;
        pressedInventoryComponent = InterfaceList::getComponent(menuArg2);
        pressedSlotIndex = menuArg1;
    }
    if (actionCode == COMPONENT_OBJSTACK_ACTION) {
        pathFound = PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 0, false, 0, menuArg1, 0, 0, 2, menuArg2, PlayerList::self->movementQueueX[0]);
        if (!pathFound) {
            PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, menuArg1, 1, 0, 2, menuArg2, PlayerList::self->movementQueueX[0]);
        }
        Cross::y = Mouse::clickY;
        Cross::x = Mouse::clickX;
        Cross::type = 2;
        Cross::milliseconds = 0;
        Protocol::outboundBuffer->p1isaac(73);
        Protocol::outboundBuffer->imp4(targetInterfaceId);
        Protocol::outboundBuffer->p2(Camera::originY + menuArg2);
        Protocol::outboundBuffer->ip2add(keyInt);
        Protocol::outboundBuffer->ip2add(menuArg1 + Camera::originX);
        Protocol::outboundBuffer->ip2(targetChildId);
    }
    if (actionCode == UNKNOWN_12) {
        Protocol::outboundBuffer->p1isaac(82);
        Protocol::outboundBuffer->p2(targetChildId);
        Protocol::outboundBuffer->imp4(menuArg2);
        Protocol::outboundBuffer->p4(targetInterfaceId);
        Protocol::outboundBuffer->ip2add(menuArg1);
    }
    if (actionCode == UNKNOWN_36) {
        if (keyInt == 0) {
            Protocol::viewportWalkState = 1;
            setWalkDestination(Player::plane, menuArg1, menuArg2);
        } else if (LoginManager::staffModLevel > 0 && Keyboard::pressedKeys[Keyboard::KEY_CTRL] && Keyboard::pressedKeys[Keyboard::KEY_SHIFT]) {
            Cheat::teleport(menuArg1 + Camera::originX, Camera::originY - -menuArg2, Player::plane);
        } else {
            Protocol::outboundBuffer->p1isaac(179);
            Protocol::outboundBuffer->p2(menuArg2 + Camera::originY);
            Protocol::outboundBuffer->p2(menuArg1 + Camera::originX);
        }
    }
    if (actionCode == UNKNOWN_6) {
        player = PlayerList::players[keyInt];
        if (player != nullptr) {
            PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, player->movementQueueX[0], 1, 0, 2, player->movementQueueY[0], PlayerList::self->movementQueueX[0]);
            Cross::y = Mouse::clickY;
            Cross::milliseconds = 0;
            Cross::type = 2;
            Cross::x = Mouse::clickX;
            Protocol::outboundBuffer->p1isaac(106);
            Protocol::outboundBuffer->p2(keyInt);
        }
    }
    if (actionCode == OBJSTACK_ACTION_2) {
        if (client::game == 1) {
            PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, menuArg1, 1, 0, 2, menuArg2, PlayerList::self->movementQueueX[0]);
        } else {
            pathFound = PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 0, false, 0, menuArg1, 0, 0, 2, menuArg2, PlayerList::self->movementQueueX[0]);
            if (!pathFound) {
                PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, menuArg1, 1, 0, 2, menuArg2, PlayerList::self->movementQueueX[0]);
            }
        }
        Cross::y = Mouse::clickY;
        Cross::milliseconds = 0;
        Cross::x = Mouse::clickX;
        Cross::type = 2;
        Protocol::outboundBuffer->p1isaac(33);
        Protocol::outboundBuffer->p2(keyInt);
        Protocol::outboundBuffer->p2(Camera::originX + menuArg1);
        Protocol::outboundBuffer->ip2(Camera::originY + menuArg2);
    }
    if (actionCode == NPC_ACTION_2) {
        npc = NpcList::npcs[keyInt];
        if (npc != nullptr) {
            PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, npc->movementQueueX[0], 1, 0, 2, npc->movementQueueY[0], PlayerList::self->movementQueueX[0]);
            Cross::x = Mouse::clickX;
            Cross::milliseconds = 0;
            Cross::y = Mouse::clickY;
            Cross::type = 2;
            Protocol::outboundBuffer->p1isaac(3);
            Protocol::outboundBuffer->ip2add(keyInt);
        }
    }
    if (actionCode >= 7990 && actionCode <= 7999) {
        int index = actionCode - 7990;
        jext::pluginMiniMenuCustomActions()[index]->run();
    }
    if (itemTargetMode != 0) {
        itemTargetMode = 0;
        InterfaceList::redraw(InterfaceList::getComponent(MiniMap::selectedComponentId));
    }
    if (isTargeting) {
        cancelTargeting();
    }
    if (pressedInventoryComponent != nullptr && MiniMenu::itemInteractionTick == 0) {
        InterfaceList::redraw(pressedInventoryComponent);
    }
}

jvm::Ref<JagString> MiniMenu::getCombatLevelColor(int otherLevel, int selfLevel) {
    int delta = selfLevel - otherLevel;
    if (delta < -9) {
        return COLOR_RED;
    } else if (delta < -6) {
        return COLOR_LIGHT_RED;
    } else if (delta < -3) {
        return COLOR_ORANGE;
    } else if (delta < 0) {
        return COLOR_LIGHT_ORANGE;
    } else if (delta > 9) {
        return COLOR_GREEN;
    } else if (delta > 6) {
        return COLOR_LIGHT_GREEN;
    } else if (delta <= 3) {
        return delta > 0 ? COLOR_YELLOW_GREEN : COLOR_YELLOW;
    } else {
        return COLOR_BRIGHT_GREEN;
    }
}

void MiniMenu::addEntries(int screenY, int width, int height, int screenX, int mouseY, int mouseX) {
    int i = 0;
    int x = 0;
    if (itemTargetMode == 0) {
        int upperY = Rasteriser::screenUpperY;
        i = Rasteriser::screenLowerY;
        int upperX = Rasteriser::screenUpperX;
        int lowerX = Rasteriser::screenLowerX;
        int worldX = jvm::idiv((mouseX - screenX) * (upperX - lowerX), width) + lowerX;
        x = i + jvm::idiv((upperY - i) * (mouseY - screenY), height);
        if (isTargeting && (targetMask & 0x40) != 0) {
            jvm::Ref<Component> targetComponent = InterfaceList::getComponent(targetInterfaceId, targetChildId);
            if (targetComponent == nullptr) {
                cancelTargeting();
            } else {
                add(targetCursorId, INT64_C(0), ARROW_SUFFIX, worldX, (int16_t)11, targetVerb, x);
            }
        } else {
            if (client::game == 1) {
                add(-1, INT64_C(0), JagString::EMPTY, worldX, (int16_t)36, LocalizedText::FACEHERE, x);
            }
            add(-1, INT64_C(0), JagString::EMPTY, worldX, (int16_t)60, walkText, x);
        }
    }
    int64_t lastKey = INT64_C(-1);
    for (i = 0; i < pickResultCount; i++) {
        int64_t pickKey = Model::pickResults[i];
        x = (int)pickKey & 0x7F;
        int entityType = ((int)pickKey >> 29) & 0x3;
        int entityId = (int)(jvm::lushr(pickKey, 32)) & 2147483647;
        int y = ((int)pickKey >> 7) & 0x7F;
        if (pickKey != lastKey) {
            lastKey = pickKey;
            int j = 0;
            if (entityType == 2 && SceneGraph::isLocValid(Player::plane, x, y, pickKey)) {
                jvm::Ref<LocType> locType = LocTypeList::get(entityId);
                if (locType->multiLocs != nullptr) {
                    locType = locType->getMultiLoc();
                }
                if (locType == nullptr) {
                    continue;
                }
                if (itemTargetMode == 1) {
                    add(MiniMap::useCursor, pickKey, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{selectedObjText, ARROW_CYAN, locType->name}), x, (int16_t)14, LocalizedText::USE, y);
                } else if (isTargeting) {
                    jvm::Ref<ParamType> paramType = targetParamId == -1 ? jvm::Ref<ParamType>() : ParamTypeList::get(targetParamId);
                    if ((targetMask & 0x4) != 0 && ((paramType == nullptr) || (locType->getParam(paramType->defaultInt, targetParamId) != paramType->defaultInt))) {
                        add(targetCursorId, pickKey, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{targetOpBase, ARROW_CYAN, locType->name}), x, (int16_t)38, targetVerb, y);
                    }
                } else {
                    jvm::JArray<jvm::Ref<JagString> > locOps = locType->ops;
                    if (DEBUG_OPS) {
                        locOps = annotateOps(locOps);
                    }
                    if (locOps != nullptr) {
                        for (j = 4; j >= 0; j--) {
                            if (locOps[j] != nullptr) {
                                int16_t actionId = (int16_t)0;
                                if (j == 0) {
                                    actionId = (int16_t)42;
                                }
                                if (j == 1) {
                                    actionId = (int16_t)50;
                                }
                                int cursorId = -1;
                                if (j == 2) {
                                    actionId = (int16_t)49;
                                }
                                if (locType->cursor1Op == j) {
                                    cursorId = locType->cursor1;
                                }
                                if (j == 3) {
                                    actionId = (int16_t)46;
                                }
                                if (j == locType->cursor2Op) {
                                    cursorId = locType->cursor2;
                                }
                                if (j == 4) {
                                    actionId = (int16_t)1001;
                                }
                                add(cursorId, pickKey, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{COLOR_CYAN, locType->name}), x, actionId, locOps[j], y);
                            }
                        }
                    }
                    add(MiniMap::examineCursor, (int64_t)locType->id, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{COLOR_CYAN, locType->name}), x, (int16_t)1004, LocalizedText::EXAMINE, y);
                }
            }
            int otherFineX = 0;
            int otherFineY = 0;
            int minFineX = 0;
            int k = 0;
            jvm::Ref<Npc> otherNpc;
            jvm::Ref<Player> otherPlayer;
            if (entityType == 1) {
                jvm::Ref<Npc> npc = NpcList::npcs[entityId];
                if (((npc->type->size & 0x1) == 0 && (npc->xFine & 0x7F) == 0 && (npc->yFine & 0x7F) == 0) || ((npc->type->size & 0x1) == 1 && (npc->xFine & 0x7F) == 64 && (npc->yFine & 0x7F) == 64)) {
                    minFineX = npc->xFine + 64 - npc->type->size * 64;
                    j = npc->yFine - (npc->type->size - 1) * 64;
                    for (k = 0; k < NpcList::size; k++) {
                        otherNpc = NpcList::npcs[NpcList::ids[k]];
                        otherFineX = otherNpc->xFine + 64 - otherNpc->type->size * 64;
                        otherFineY = otherNpc->yFine + 64 - otherNpc->type->size * 64;
                        if (otherNpc != nullptr && npc != otherNpc && otherFineX >= minFineX && npc->type->size - ((otherFineX - minFineX) >> 7) >= otherNpc->type->size && j <= otherFineY && otherNpc->type->size <= npc->type->size - ((otherFineY - j) >> 7)) {
                            addNpcEntries(otherNpc->type, x, NpcList::ids[k], y);
                        }
                    }
                    for (k = 0; k < PlayerList::size; k++) {
                        otherPlayer = PlayerList::players[PlayerList::ids[k]];
                        otherFineX = otherPlayer->xFine + 64 - otherPlayer->getSize() * 64;
                        otherFineY = otherPlayer->yFine + 64 - otherPlayer->getSize() * 64;
                        if (otherPlayer != nullptr && otherFineX >= minFineX && otherPlayer->getSize() <= npc->type->size - ((otherFineX - minFineX) >> 7) && otherFineY >= j && otherPlayer->getSize() <= npc->type->size - ((otherFineY - j) >> 7)) {
                            addPlayerEntries(PlayerList::ids[k], y, otherPlayer, x);
                        }
                    }
                }
                addNpcEntries(npc->type, x, entityId, y);
            }
            if (entityType == 0) {
                jvm::Ref<Player> player = PlayerList::players[entityId];
                if ((player->xFine & 0x7F) == 64 && (player->yFine & 0x7F) == 64) {
                    minFineX = player->xFine - (player->getSize() - 1) * 64;
                    j = player->yFine + 64 - player->getSize() * 64;
                    for (k = 0; k < NpcList::size; k++) {
                        otherNpc = NpcList::npcs[NpcList::ids[k]];
                        otherFineX = otherNpc->xFine + 64 - otherNpc->type->size * 64;
                        otherFineY = otherNpc->yFine + 64 - otherNpc->type->size * 64;
                        if (otherNpc != nullptr && otherFineX >= minFineX && otherNpc->type->size <= player->getSize() - ((otherFineX - minFineX) >> 7) && otherFineY >= j && otherNpc->type->size <= player->getSize() - ((otherFineY - j) >> 7)) {
                            addNpcEntries(otherNpc->type, x, NpcList::ids[k], y);
                        }
                    }
                    for (k = 0; k < PlayerList::size; k++) {
                        otherPlayer = PlayerList::players[PlayerList::ids[k]];
                        otherFineX = otherPlayer->xFine - (otherPlayer->getSize() - 1) * 64;
                        otherFineY = otherPlayer->yFine + 64 - otherPlayer->getSize() * 64;
                        if (otherPlayer != nullptr && otherPlayer != player && minFineX <= otherFineX && [&]() -> bool { int seq1 = otherPlayer->getSize(); return seq1 <= player->getSize() - ((otherFineX - minFineX) >> 7); }() && otherFineY >= j && [&]() -> bool { int seq2 = otherPlayer->getSize(); return seq2 <= player->getSize() - ((otherFineY - j) >> 7); }()) {
                            addPlayerEntries(PlayerList::ids[k], y, otherPlayer, x);
                        }
                    }
                }
                addPlayerEntries(entityId, y, player, x);
            }
            if (entityType == 3) {
                jvm::Ref<LinkedList> objStacks = SceneGraph::objStacks[Player::plane][x][y];
                if (objStacks != nullptr) {
                    for (jvm::Ref<ObjStackNode> node = jvm::jcast<ObjStackNode>(objStacks->tail()); node != nullptr; node = jvm::jcast<ObjStackNode>(objStacks->prev())) {
                        j = node->value->type;
                        jvm::Ref<ObjType> objType = ObjTypeList::get(j);
                        if (itemTargetMode == 1) {
                            add(MiniMap::useCursor, (int64_t)j, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{selectedObjText, ARROW_ORANGE, objType->name}), x, (int16_t)33, LocalizedText::USE, y);
                        } else if (isTargeting) {
                            jvm::Ref<ParamType> paramType = targetParamId == -1 ? jvm::Ref<ParamType>() : ParamTypeList::get(targetParamId);
                            if ((targetMask & 0x1) != 0 && ((paramType == nullptr) || (objType->getParam(paramType->defaultInt, targetParamId) != paramType->defaultInt))) {
                                add(targetCursorId, (int64_t)j, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{targetOpBase, ARROW_ORANGE, objType->name}), x, (int16_t)39, targetVerb, y);
                            }
                        } else {
                            jvm::JArray<jvm::Ref<JagString> > objOps = objType->ops;
                            if (DEBUG_OPS) {
                                objOps = annotateOps(objOps);
                            }
                            for (otherFineX = 4; otherFineX >= 0; otherFineX--) {
                                if (objOps != nullptr && objOps[otherFineX] != nullptr) {
                                    int8_t actionCode = (int8_t)0;
                                    if (otherFineX == 0) {
                                        actionCode = (int8_t)21;
                                    }
                                    if (otherFineX == 1) {
                                        actionCode = (int8_t)34;
                                    }
                                    int cursorId = -1;
                                    if (otherFineX == objType->cursor1Op) {
                                        cursorId = objType->cursor1;
                                    }
                                    if (otherFineX == 2) {
                                        actionCode = (int8_t)18;
                                    }
                                    if (objType->cursor2Op == otherFineX) {
                                        cursorId = objType->cursor2;
                                    }
                                    if (otherFineX == 3) {
                                        actionCode = (int8_t)20;
                                    }
                                    if (otherFineX == 4) {
                                        actionCode = (int8_t)24;
                                    }
                                    add(cursorId, (int64_t)j, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{COLOR_ITEM_ORANGE, objType->name}), x, (int16_t)actionCode, objOps[otherFineX], y);
                                }
                            }
                            add(MiniMap::examineCursor, (int64_t)j, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{COLOR_ITEM_ORANGE, objType->name}), x, (int16_t)1002, LocalizedText::EXAMINE, y);
                        }
                    }
                }
            }
        }
    }
}

jvm::Ref<JagString> MiniMenu::getTooltipText() {
    jvm::Ref<JagString> tooltipText;
    if (itemTargetMode == 1 && MiniMenu::size < 2) {
        tooltipText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::USE, LocalizedText::MINISEPARATOR, selectedObjText, ARROW_SUFFIX});
    } else if (isTargeting && MiniMenu::size < 2) {
        tooltipText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{targetVerb, LocalizedText::MINISEPARATOR, targetOpBase, ARROW_SUFFIX});
    } else if (Cheat::shiftClick && Keyboard::pressedKeys[Keyboard::KEY_SHIFT] && MiniMenu::size > 2) {
        tooltipText = getOp(size - 2);
    } else {
        tooltipText = getOp(size - 1);
    }
    if (size > 2) {
        tooltipText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{tooltipText, MORE_OPTIONS_PREFIX, JagString::parseInt(size - 2), LocalizedText::MOREOPTIONS});
    }
    return tooltipText;
}

jvm::JArray<jvm::Ref<JagString> > MiniMenu::annotateOps(jvm::JArray<jvm::Ref<JagString> > ops) {
    jvm::JArray<jvm::Ref<JagString> > annotatedOps = jvm::JArray<jvm::Ref<JagString> >(5);
    for (int i = 0; i < 5; i++) {
        annotatedOps[i] = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{JagString::parseInt(i), COLON_SEPARATOR});
        if (ops != nullptr && ops[i] != nullptr) {
            annotatedOps[i] = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{annotatedOps[i], ops[i]});
        }
    }
    return annotatedOps;
}

void MiniMenu::addNpcEntries(jvm::Ref<NpcType> npcType, int npcIndex, int key, int intArg2) {
    if (size >= 400) {
        return;
    }
    if (npcType->multiNpcs != nullptr) {
        npcType = npcType->getMultiNpc();
    }
    if ((npcType == nullptr) || !npcType->interactive) {
        return;
    }
    jvm::Ref<JagString> npcName = npcType->name;
    if (npcType->combatLevel != 0) {
        jvm::Ref<JagString> levelLabel = client::game == 1 ? LocalizedText::RATING : LocalizedText::LEVEL;
        npcName = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{npcName, getCombatLevelColor(npcType->combatLevel, PlayerList::self->combatLevel), OPEN_PARENTHESIS, levelLabel, JagString::parseInt(npcType->combatLevel), CLOSE_PARENTHESIS});
    }
    if (itemTargetMode == 1) {
        add(MiniMap::useCursor, (int64_t)key, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{selectedObjText, ARROW_YELLOW, npcName}), npcIndex, (int16_t)26, LocalizedText::USE, intArg2);
    } else if (isTargeting) {
        jvm::Ref<ParamType> paramType = targetParamId == -1 ? jvm::Ref<ParamType>() : ParamTypeList::get(targetParamId);
        if ((targetMask & 0x2) != 0 && ((paramType == nullptr) || (npcType->getParam(targetParamId, paramType->defaultInt) != paramType->defaultInt))) {
            add(targetCursorId, (int64_t)key, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{targetOpBase, ARROW_YELLOW, npcName}), npcIndex, (int16_t)45, targetVerb, intArg2);
        }
    } else {
        jvm::JArray<jvm::Ref<JagString> > npcOps = npcType->ops;
        if (DEBUG_OPS) {
            npcOps = annotateOps(npcOps);
        }
        int opIndex = 0;
        if (npcOps != nullptr) {
            for (opIndex = 4; opIndex >= 0; opIndex--) {
                if (npcOps[opIndex] != nullptr && ((client::game != 0) || !npcOps[opIndex]->equalsIgnoreCase(LocalizedText::ATTACK))) {
                    int8_t actionCode = (int8_t)0;
                    if (opIndex == 0) {
                        actionCode = (int8_t)17;
                    }
                    if (opIndex == 1) {
                        actionCode = (int8_t)16;
                    }
                    int cursorId = -1;
                    if (opIndex == 2) {
                        actionCode = (int8_t)4;
                    }
                    if (opIndex == 3) {
                        actionCode = (int8_t)19;
                    }
                    if (npcType->cursor1Op == opIndex) {
                        cursorId = npcType->cursor1;
                    }
                    if (opIndex == npcType->cursor2Op) {
                        cursorId = npcType->cursor2;
                    }
                    if (opIndex == 4) {
                        actionCode = (int8_t)2;
                    }
                    add(cursorId, (int64_t)key, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{COLOR_YELLOW, npcName}), npcIndex, (int16_t)actionCode, npcOps[opIndex], intArg2);
                }
            }
        }
        if (client::game == 0 && npcOps != nullptr) {
            for (opIndex = 4; opIndex >= 0; opIndex--) {
                if (npcOps[opIndex] != nullptr && npcOps[opIndex]->equalsIgnoreCase(LocalizedText::ATTACK)) {
                    int16_t priority = (int16_t)0;
                    if (npcType->combatLevel > PlayerList::self->combatLevel) {
                        priority = (int16_t)2000;
                    }
                    int16_t attackActionCode = (int16_t)0;
                    if (opIndex == 0) {
                        attackActionCode = (int16_t)17;
                    }
                    if (opIndex == 1) {
                        attackActionCode = (int16_t)16;
                    }
                    if (opIndex == 2) {
                        attackActionCode = (int16_t)4;
                    }
                    if (opIndex == 3) {
                        attackActionCode = (int16_t)19;
                    }
                    if (opIndex == 4) {
                        attackActionCode = (int16_t)2;
                    }
                    if (attackActionCode != 0) {
                        attackActionCode += priority;
                    }
                    add(npcType->attackCursor, (int64_t)key, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{COLOR_YELLOW, npcName}), npcIndex, attackActionCode, npcOps[opIndex], intArg2);
                }
            }
        }
        add(MiniMap::examineCursor, (int64_t)key, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{COLOR_YELLOW, npcName}), npcIndex, (int16_t)1007, LocalizedText::EXAMINE, intArg2);
    }
}

void MiniMenu::addPlayerEntries(int playerIndex, int key, jvm::Ref<Player> other, int intArg2) {
    if ((PlayerList::self == other) || (size >= 400)) {
        return;
    }
    jvm::Ref<JagString> string;
    if (other->skill == 0) {
        bool withinCombatRange = true;
        if (PlayerList::self->combatRange != -1 && other->combatRange != -1) {
            int highestCombatLevel = std::max<int>(other->combatLevel, PlayerList::self->combatLevel);
            int highestCombatRange = std::min<int>(other->combatRange, PlayerList::self->combatRange);
            int calc = (highestCombatLevel * 10) / 100 + highestCombatRange + 5;
            int combatDelta = PlayerList::self->combatLevel - other->combatLevel;
            if (combatDelta < 0) {
                combatDelta = -combatDelta;
            }
            if (calc < combatDelta) {
                withinCombatRange = false;
            }
        }
        jvm::Ref<JagString> levelLabel = client::game == 1 ? LocalizedText::RATING : LocalizedText::LEVEL;
        if (other->combatLevelWithSummoning > other->combatLevel) {
            string = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{other->getName(), withinCombatRange ? getCombatLevelColor(other->combatLevel, PlayerList::self->combatLevel) : COLOR_WHITE, OPEN_PARENTHESIS, levelLabel, JagString::parseInt(other->combatLevel), PLUS, JagString::parseInt(other->combatLevelWithSummoning - other->combatLevel), CLOSE_PARENTHESIS});
        } else {
            string = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{other->getName(), withinCombatRange ? getCombatLevelColor(other->combatLevel, PlayerList::self->combatLevel) : COLOR_WHITE, OPEN_PARENTHESIS, levelLabel, JagString::parseInt(other->combatLevel), CLOSE_PARENTHESIS});
        }
    } else {
        string = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{other->getName(), OPEN_PARENTHESIS, LocalizedText::SKILL, JagString::parseInt(other->skill), CLOSE_PARENTHESIS});
    }
    int i = 0;
    if (itemTargetMode == 1) {
        add(MiniMap::useCursor, (int64_t)playerIndex, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{selectedObjText, ARROW_WHITE, string}), intArg2, (int16_t)1, LocalizedText::USE, key);
    } else if (!isTargeting) {
        for (i = 7; i >= 0; i--) {
            if (Player::options[i] != nullptr) {
                int16_t priority = (int16_t)0;
                if (client::game == 0 && Player::options[i]->equalsIgnoreCase(LocalizedText::ATTACK)) {
                    if (other->combatLevel > PlayerList::self->combatLevel) {
                        priority = (int16_t)2000;
                    }
                    if (PlayerList::self->team != 0 && other->team != 0) {
                        if (PlayerList::self->team == other->team) {
                            priority = (int16_t)2000;
                        } else {
                            priority = (int16_t)0;
                        }
                    }
                } else if (Player::secondaryOptions[i]) {
                    priority = (int16_t)2000;
                }
                int16_t baseActionCode = PLAYER_OPTION_ACTION_CODES[i];
                int16_t actionCode = (int16_t)(baseActionCode + priority);
                add(Player::cursors[i], (int64_t)playerIndex, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{COLOR_WHITE, string}), intArg2, actionCode, Player::options[i], key);
            }
        }
    } else if ((targetMask & 0x8) != 0) {
        add(targetCursorId, (int64_t)playerIndex, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{targetOpBase, ARROW_WHITE, string}), intArg2, (int16_t)15, targetVerb, key);
    }
    for (i = 0; i < size; i++) {
        if (actions[i] == 60) {
            opBases[i] = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{COLOR_WHITE, string});
            break;
        }
    }
}

int MiniMenu::getOpCursor(int opIndex, jvm::Ref<Component> component) {
    if (!InterfaceList::getServerActiveProperties(component)->isButtonEnabled(opIndex) && component->onOptionClick == nullptr) {
        return -1;
    } else if ((component->dragTargets == nullptr) || (opIndex >= component->dragTargets.length())) {
        return -1;
    } else {
        return component->dragTargets[opIndex];
    }
}

void MiniMenu::setWalkDestination(int plane, int tileX, int tileY) {
    walkPending = true;
    walkDestPlane = plane;
    walkDestTileX = tileX;
    walkDestTileY = tileY;
    clickTileX = -1;
    clickTileY = -1;
}

bool MiniMenu::isComponentOptionAction(int index) {
    if (index < 0) {
        return false;
    }
    int action = (int)actions[index];
    if (action >= 2000) {
        action -= 2000;
    }
    return action == 1003;
}

bool MiniMenu::handleSpecialButtonAction(jvm::Ref<Component> component) {
    if (component->clientCode == 205) {
        Protocol::logoutOnDisconnectTimer = 250;
        return true;
    } else {
        return false;
    }
}

void MiniMenu::cancelTargeting() {
    if (!isTargeting) {
        return;
    }
    jvm::Ref<Component> component = InterfaceList::getComponent(targetInterfaceId, targetChildId);
    if (component != nullptr && component->onUseWith != nullptr) {
        jvm::Ref<HookRequest> hookRequest = jvm::jnew<HookRequest>();
        hookRequest->arguments = component->onUseWith;
        hookRequest->source = component;
        ScriptRunner::run(hookRequest);
    }
    isTargeting = false;
    defaultCursorId = -1;
    InterfaceList::redraw(component);
}

void MiniMenu::startTargeting(int interfaceId, int childId, int mask, int paramId, int cursorId, int defaultCursor) {
    jvm::Ref<Component> component = InterfaceList::getComponent(interfaceId, childId);
    if (component != nullptr && component->onUse != nullptr) {
        jvm::Ref<HookRequest> hookRequest = jvm::jnew<HookRequest>();
        hookRequest->source = component;
        hookRequest->arguments = component->onUse;
        ScriptRunner::run(hookRequest);
    }
    targetChildId = childId;
    targetParamId = paramId;
    targetInterfaceId = interfaceId;
    targetMask = mask;
    isTargeting = true;
    targetCursorId = cursorId;
    defaultCursorId = defaultCursor;
    InterfaceList::redraw(component);
}

void MiniMenu::renderTooltip(jvm::Ref<Component> component, int y, int x) {
    if (size < 2 && MiniMenu::itemTargetMode == 0 && !isTargeting) {
        return;
    }
    jvm::Ref<JagString> tooltipText = getTooltipText();
    if (component == nullptr) {
        int wavyWidth = Fonts::b12Full->renderWavyText(tooltipText, x + 4, y - -15, client::aRandom1, gregorianDateSeed);
        InterfaceList::redrawScreen(x + 4, Fonts::b12Full->getStringWidth(tooltipText) + wavyWidth, y, 15);
        return;
    }
    jvm::Ref<Font> font = component->getFont(Sprites::nameIcons);
    if (font == nullptr) {
        font = Fonts::b12Full;
    }
    font->renderWavyTextAligned(tooltipText, x, y, component->width, component->height, component->color, component->shadowColor, component->halign, component->valign, client::aRandom1, gregorianDateSeed, tooltipBounds);
    InterfaceList::redrawScreen(tooltipBounds[0], tooltipBounds[2], tooltipBounds[1], tooltipBounds[3]);
}

void MiniMenu::processClick() {
    if (clickProcessingState == 2) {
        if (ScriptRunner::interfaceMouseX == Mouse::lastHandledClickX && ScriptRunner::interfaceMouseY == Mouse::lastHandledClickY) {
            clickProcessingState = 0;
            if (Cheat::shiftClick && Keyboard::pressedKeys[Keyboard::KEY_SHIFT] && MiniMenu::size > 2) {
                doAction(size - 2);
            } else {
                doAction(size - 1);
            }
        }
    } else if (ScriptRunner::interfaceMouseX == Mouse::clickX && ScriptRunner::interfaceMouseY == Mouse::clickY) {
        clickProcessingState = 0;
        if (Cheat::shiftClick && Keyboard::pressedKeys[Keyboard::KEY_SHIFT] && MiniMenu::size > 2) {
            doAction(size - 2);
        } else {
            doAction(size - 1);
        }
    } else {
        Mouse::lastHandledClickY = Mouse::clickY;
        clickProcessingState = 2;
        Mouse::lastHandledClickX = Mouse::clickX;
    }
}

void MiniMenu::sendComponentClickPacket(int slot, int componentId) {
    Protocol::outboundBuffer->p1isaac(132);
    Protocol::outboundBuffer->imp4(componentId);
    Protocol::outboundBuffer->ip2(slot);
}

void MiniMenu::drawA() {
    int menuY = InterfaceList::menuY;
    int menuWidth = InterfaceList::menuWidth;
    int menuX = InterfaceList::menuX;
    int menuHeight = InterfaceList::menuHeight;
    if (GlRenderer::enabled) {
        GlRaster::fillRect(menuX, menuY, menuWidth, menuHeight, 6116423);
        GlRaster::fillRect(menuX + 1, menuY + 1, menuWidth - 2, 16, 0);
        GlRaster::drawRect(menuX + 1, menuY + 18, menuWidth - 2, menuHeight + -19, 0);
    } else {
        SoftwareRaster::fillRect(menuX, menuY, menuWidth, menuHeight, 6116423);
        SoftwareRaster::fillRect(menuX + 1, menuY + 1, menuWidth - 2, 16, 0);
        SoftwareRaster::drawRect(menuX + 1, menuY + 18, menuWidth - 2, menuHeight + -19, 0);
    }
    Fonts::b12Full->renderLeft(LocalizedText::CHOOSE_OPTION, menuX + 3, menuY + 14, 6116423, -1);
    int mouseY = Mouse::lastMouseY;
    int mouseX = Mouse::lastMouseX;
    for (int i = 0; i < size; i++) {
        int entryY = (size - i - 1) * 15 + menuY + 31;
        int color = 16777215;
        if (menuX < mouseX && mouseX < menuX + menuWidth && entryY - 13 < mouseY && mouseY < entryY + 3) {
            color = 16776960;
        }
        Fonts::b12Full->renderLeft(getOp(i), menuX + 3, entryY, color, 0);
    }
    InterfaceList::forceRedrawScreen(InterfaceList::menuX, InterfaceList::menuY, InterfaceList::menuHeight, InterfaceList::menuWidth);
}

void MiniMenu::drawB() {
    int menuX = InterfaceList::menuX;
    int menuY = InterfaceList::menuY;
    int menuHeight = InterfaceList::menuHeight;
    int menuWidth = InterfaceList::menuWidth;
    if ((LoginManager::menuHeaderFillSprite == nullptr) || (LoginManager::menuHeaderEdgeSprite == nullptr)) {
        if (client::js5Archive8->isFileReady(LoginManager::menuHeaderFillSpriteId) && client::js5Archive8->isFileReady(LoginManager::menuHeaderEdgeSpriteId)) {
            LoginManager::menuHeaderFillSprite = SoftwareSprite::loadSoftwareAlphaSprite(client::js5Archive8, LoginManager::menuHeaderFillSpriteId);
            LoginManager::menuHeaderEdgeSprite = SoftwareSprite::loadSoftwareAlphaSprite(client::js5Archive8, LoginManager::menuHeaderEdgeSpriteId);
            if (GlRenderer::enabled) {
                if (jvm::instanceOf<SoftwareAlphaSprite>(LoginManager::menuHeaderFillSprite)) {
                    LoginManager::menuHeaderFillSprite = jvm::jnew<GlAlphaSprite>(jvm::jcast<SoftwareSprite>(LoginManager::menuHeaderFillSprite));
                } else {
                    LoginManager::menuHeaderFillSprite = jvm::jnew<GlSprite>(jvm::jcast<SoftwareSprite>(LoginManager::menuHeaderFillSprite));
                }
                if (jvm::instanceOf<SoftwareAlphaSprite>(LoginManager::menuHeaderEdgeSprite)) {
                    LoginManager::menuHeaderEdgeSprite = jvm::jnew<GlAlphaSprite>(jvm::jcast<SoftwareSprite>(LoginManager::menuHeaderEdgeSprite));
                } else {
                    LoginManager::menuHeaderEdgeSprite = jvm::jnew<GlSprite>(jvm::jcast<SoftwareSprite>(LoginManager::menuHeaderEdgeSprite));
                }
            }
        } else if (GlRenderer::enabled) {
            GlRaster::fillRectAlpha(menuX, menuY, menuWidth, 20, LoginManager::menuFillColor, 256 - LoginManager::menuFillTransparency);
        } else {
            SoftwareRaster::fillRectAlpha(menuX, menuY, menuWidth, 20, LoginManager::menuFillColor, 256 - LoginManager::menuFillTransparency);
        }
    }
    int mouseX = 0;
    int mouseY = 0;
    if (LoginManager::menuHeaderFillSprite != nullptr && LoginManager::menuHeaderEdgeSprite != nullptr) {
        mouseX = jvm::idiv(menuWidth, LoginManager::menuHeaderFillSprite->width);
        for (mouseY = 0; mouseY < mouseX; mouseY++) {
            LoginManager::menuHeaderFillSprite->render(mouseY * LoginManager::menuHeaderFillSprite->width + menuX, menuY);
        }
        LoginManager::menuHeaderEdgeSprite->render(menuX, menuY);
        LoginManager::menuHeaderEdgeSprite->renderHorizontalFlip(menuX + menuWidth - LoginManager::menuHeaderEdgeSprite->width, menuY);
    }
    Fonts::b12Full->renderLeft(LocalizedText::CHOOSE_OPTION, menuX + 3, menuY + 14, LoginManager::menuTextColor, -1);
    if (GlRenderer::enabled) {
        GlRaster::fillRectAlpha(menuX, menuY + 20, menuWidth, menuHeight - 20, LoginManager::menuFillColor, 256 - LoginManager::menuFillTransparency);
    } else {
        SoftwareRaster::fillRectAlpha(menuX, menuY + 20, menuWidth, menuHeight - 20, LoginManager::menuFillColor, 256 - LoginManager::menuFillTransparency);
    }
    mouseY = Mouse::lastMouseY;
    mouseX = Mouse::lastMouseX;
    int i = 0;
    int entryY = 0;
    for (i = 0; i < size; i++) {
        entryY = (size - i - 1) * 15 + menuY + 35;
        if (menuX < mouseX && mouseX < menuX + menuWidth && mouseY > entryY - 13 && mouseY < entryY + 3) {
            if (GlRenderer::enabled) {
                GlRaster::fillRectAlpha(menuX, entryY - 13, menuWidth, 16, LoginManager::menuHighlightColor, 256 - LoginManager::menuHighlightTransparency);
            } else {
                SoftwareRaster::fillRectAlpha(menuX, entryY - 13, menuWidth, 16, LoginManager::menuHighlightColor, 256 - LoginManager::menuHighlightTransparency);
            }
        }
    }
    if (((LoginManager::menuBottomFillSprite == nullptr) || (LoginManager::menuSideFillSprite == nullptr) || (LoginManager::menuBottomEdgeSprite == nullptr)) && client::js5Archive8->isFileReady(LoginManager::menuBottomFillSpriteId) && client::js5Archive8->isFileReady(LoginManager::menuSideFillSpriteId) && client::js5Archive8->isFileReady(LoginManager::menuBottomEdgeSpriteId)) {
        LoginManager::menuBottomFillSprite = SoftwareSprite::loadSoftwareAlphaSprite(client::js5Archive8, LoginManager::menuBottomFillSpriteId);
        LoginManager::menuSideFillSprite = SoftwareSprite::loadSoftwareAlphaSprite(client::js5Archive8, LoginManager::menuSideFillSpriteId);
        LoginManager::menuBottomEdgeSprite = SoftwareSprite::loadSoftwareAlphaSprite(client::js5Archive8, LoginManager::menuBottomEdgeSpriteId);
        if (GlRenderer::enabled) {
            if (jvm::instanceOf<SoftwareAlphaSprite>(LoginManager::menuBottomFillSprite)) {
                LoginManager::menuBottomFillSprite = jvm::jnew<GlAlphaSprite>(jvm::jcast<SoftwareSprite>(LoginManager::menuBottomFillSprite));
            } else {
                LoginManager::menuBottomFillSprite = jvm::jnew<GlSprite>(jvm::jcast<SoftwareSprite>(LoginManager::menuBottomFillSprite));
            }
            if (jvm::instanceOf<SoftwareAlphaSprite>(LoginManager::menuSideFillSprite)) {
                LoginManager::menuSideFillSprite = jvm::jnew<GlAlphaSprite>(jvm::jcast<SoftwareSprite>(LoginManager::menuSideFillSprite));
            } else {
                LoginManager::menuSideFillSprite = jvm::jnew<GlSprite>(jvm::jcast<SoftwareSprite>(LoginManager::menuSideFillSprite));
            }
            if (jvm::instanceOf<SoftwareAlphaSprite>(LoginManager::menuBottomEdgeSprite)) {
                LoginManager::menuBottomEdgeSprite = jvm::jnew<GlAlphaSprite>(jvm::jcast<SoftwareSprite>(LoginManager::menuBottomEdgeSprite));
            } else {
                LoginManager::menuBottomEdgeSprite = jvm::jnew<GlSprite>(jvm::jcast<SoftwareSprite>(LoginManager::menuBottomEdgeSprite));
            }
        }
    }
    int textColor = 0;
    if (LoginManager::menuBottomFillSprite != nullptr && LoginManager::menuSideFillSprite != nullptr && LoginManager::menuBottomEdgeSprite != nullptr) {
        i = jvm::idiv(menuWidth, LoginManager::menuBottomFillSprite->width);
        for (entryY = 0; entryY < i; entryY++) {
            LoginManager::menuBottomFillSprite->render(menuX + LoginManager::menuBottomFillSprite->width * entryY, menuHeight + menuY + -LoginManager::menuBottomFillSprite->height);
        }
        entryY = jvm::idiv((menuHeight - 20), LoginManager::menuSideFillSprite->height);
        for (textColor = 0; textColor < entryY; textColor++) {
            LoginManager::menuSideFillSprite->render(menuX, menuY + textColor * LoginManager::menuSideFillSprite->height + 20);
            LoginManager::menuSideFillSprite->renderHorizontalFlip(menuX + menuWidth - LoginManager::menuSideFillSprite->width, menuY + 20 + textColor * LoginManager::menuSideFillSprite->height);
        }
        LoginManager::menuBottomEdgeSprite->render(menuX, menuHeight + menuY - LoginManager::menuBottomEdgeSprite->height);
        LoginManager::menuBottomEdgeSprite->renderHorizontalFlip(menuX + menuWidth - LoginManager::menuBottomEdgeSprite->width, menuY - -menuHeight + -LoginManager::menuBottomEdgeSprite->height);
    }
    for (i = 0; i < size; i++) {
        entryY = (size - i - 1) * 15 + menuY + 35;
        textColor = LoginManager::menuTextColor;
        if (menuX < mouseX && menuWidth + menuX > mouseX && entryY - 13 < mouseY && mouseY < entryY + 3) {
            textColor = LoginManager::menuHighlightTextColor;
        }
        Fonts::b12Full->renderLeft(getOp(i), menuX + 3, entryY, textColor, 0);
    }
    InterfaceList::forceRedrawScreen(InterfaceList::menuX, InterfaceList::menuY, InterfaceList::menuHeight, InterfaceList::menuWidth);
}

// static initializers, in Java's textual order
void MiniMenu::clinit() {
    COLOR_GREEN = JagString::parse(jvm::String("<col=00ff00>"));
    ARROW_ORANGE = JagString::parse(jvm::String(" )2> <col=ff9040>"));
    ops = jvm::JArray<jvm::Ref<JagString> >(500);
    opBases = jvm::JArray<jvm::Ref<JagString> >(500);
    actions = jvm::JArray<int16_t>(500);
    cursors = jvm::JArray<int>(500);
    keys = jvm::JArray<int64_t>(500);
    intArgs1 = jvm::JArray<int>(500);
    intArgs2 = jvm::JArray<int>(500);
    COLOR_RED = JagString::parse(jvm::String("<col=ff0000>"));
    COLOR_LIGHT_RED = JagString::parse(jvm::String("<col=ff3000>"));
    COLOR_ORANGE = JagString::parse(jvm::String("<col=ff7000>"));
    COLOR_LIGHT_ORANGE = JagString::parse(jvm::String("<col=ffb000>"));
    COLOR_LIGHT_GREEN = JagString::parse(jvm::String("<col=40ff00>"));
    COLOR_YELLOW_GREEN = JagString::parse(jvm::String("<col=c0ff00>"));
    COLOR_YELLOW = JagString::parse(jvm::String("<col=ffff00>"));
    COLOR_BRIGHT_GREEN = JagString::parse(jvm::String("<col=80ff00>"));
    ARROW_SUFFIX = JagString::parse(jvm::String(" )2>"));
    MORE_OPTIONS_PREFIX = JagString::parse(jvm::String("<col=ffffff> )4 "));
    COLON_SEPARATOR = JagString::parse(jvm::String(": "));
    ARROW_YELLOW = JagString::parse(jvm::String(" )2> <col=ffff00>"));
    ARROW_PLAIN = JagString::parse(jvm::String(" )2> "));
    COLOR_ITEM_ORANGE = JagString::parse(jvm::String("<col=ff9040>"));
    CLOSE_PARENTHESIS = JagString::parse(jvm::String("(Y"));
    PLUS = JagString::parse(jvm::String(")0"));
    OPEN_PARENTHESIS = JagString::parse(jvm::String(" (X"));
    COLOR_WHITE = JagString::parse(jvm::String("<col=ffffff>"));
    ARROW_CYAN = JagString::parse(jvm::String(" )2> <col=00ffff>"));
    QUANTITY_SEPARATOR = JagString::parse(jvm::String(" x "));
    NULL_ = JagString::parse(jvm::String("null"));
    ARROW_WHITE = JagString::parse(jvm::String(" )2> <col=ffffff>"));
    COLOR_CYAN = JagString::parse(jvm::String("<col=00ffff>"));
    NULL_TEXT = JagString::parse(jvm::String("Null"));
    tooltipBounds = jvm::JArray<int>(4);
    PLAYER_OPTION_ACTION_CODES = jvm::JArray<int16_t>{(int16_t)30, (int16_t)6, (int16_t)31, (int16_t)29, (int16_t)10, (int16_t)44, (int16_t)37, (int16_t)57};
}

} // namespace rt4
