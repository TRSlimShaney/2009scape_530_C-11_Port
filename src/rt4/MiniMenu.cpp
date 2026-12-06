// rt4/MiniMenu.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- MiniMenu --------------------------------------------------------------

jvm::Ref<JagString> MiniMenu::COLOR_GREEN;
jvm::Ref<JagString> MiniMenu::ARROW_ORANGE;
jvm::JArray<jvm::Ref<JagString> > MiniMenu::ops;
jvm::JArray<jvm::Ref<JagString> > MiniMenu::opBases;
jvm::JArray<jshort> MiniMenu::actions;
jvm::JArray<jint> MiniMenu::cursors;
jvm::JArray<jlong> MiniMenu::keys;
jvm::JArray<jint> MiniMenu::intArgs1;
jvm::JArray<jint> MiniMenu::intArgs2;
jvm::Ref<JagString> MiniMenu::COLOR_RED;
jvm::Ref<JagString> MiniMenu::COLOR_LIGHT_RED;
jvm::Ref<JagString> MiniMenu::COLOR_ORANGE;
jvm::Ref<JagString> MiniMenu::COLOR_LIGHT_ORANGE;
jvm::Ref<JagString> MiniMenu::COLOR_LIGHT_GREEN;
jvm::Ref<JagString> MiniMenu::COLOR_YELLOW_GREEN;
jvm::Ref<JagString> MiniMenu::COLOR_YELLOW;
jvm::Ref<JagString> MiniMenu::COLOR_BRIGHT_GREEN;
constexpr jboolean MiniMenu::DEBUG_OPS;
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
jvm::JArray<jint> MiniMenu::tooltipBounds;
jvm::JArray<jshort> MiniMenu::PLAYER_OPTION_ACTION_CODES;
jvm::Ref<JagString> MiniMenu::selectedObjText;
jvm::Ref<JagString> MiniMenu::targetVerb;
jint MiniMenu::size = 0;
jvm::Ref<Component> MiniMenu::pressedInventoryComponent;
jvm::Ref<JagString> MiniMenu::targetOpBase;
jint MiniMenu::itemTargetMode = 0;
jint MiniMenu::targetMask;
jint MiniMenu::selectedObjId;
jint MiniMenu::targetChildId = -1;
jint MiniMenu::itemInteractionTick = 0;
jint MiniMenu::targetInterfaceId;
jboolean MiniMenu::walkPending = false;
jint MiniMenu::walkDestPlane = 0;
jint MiniMenu::walkDestTileX = 0;
jint MiniMenu::walkDestTileY = 0;
jint MiniMenu::clickTileX = -1;
jint MiniMenu::clickTileY = -1;
jint MiniMenu::clickOffsetY;
jint MiniMenu::targetCursorId;
jint MiniMenu::pressedSlotIndex = 0;
jvm::Ref<JagString> MiniMenu::walkText;
jint MiniMenu::minimapWalkState = 0;
jint MiniMenu::pickResultCount = 0;
jint MiniMenu::defaultCursorId = -1;
jint MiniMenu::selectedObjSlot;
jint MiniMenu::targetParamId;
jboolean MiniMenu::isTargeting = false;
jint MiniMenu::clickedInventoryIndex = 0;
jint MiniMenu::gregorianDateSeed;
jint MiniMenu::clickProcessingState = 0;
constexpr jint MiniMenu::WALK_HERE;
constexpr jint MiniMenu::NPC_ACTION_1;
constexpr jint MiniMenu::NPC_ACTION_2;
constexpr jint MiniMenu::NPC_ACTION_3;
constexpr jint MiniMenu::NPC_ACTION_4;
constexpr jint MiniMenu::NPC_ACTION_5;
constexpr jint MiniMenu::NPC_EXAMINE;
constexpr jint MiniMenu::PLAYER_ACTION_1;
constexpr jint MiniMenu::PLAYER_ACTION_BLOCK;
constexpr jint MiniMenu::PLAYER_ACTION_TRADE;
constexpr jint MiniMenu::PLAYER_REQ_ASSIST_ACTION;
constexpr jint MiniMenu::PLAYER_FOLLOW_ACTION;
constexpr jint MiniMenu::PLAYER_ACTION_5;
constexpr jint MiniMenu::OBJ_ACTION_1;
constexpr jint MiniMenu::OBJ_EQUIP_ACTION;
constexpr jint MiniMenu::OBJ_ACTION_4;
constexpr jint MiniMenu::OBJ_OPERATE_ACTION;
constexpr jint MiniMenu::OBJ_ACTION_5;
constexpr jint MiniMenu::OBJ_EXAMINE;
constexpr jint MiniMenu::OBJ_PLAYER_ACTION;
constexpr jint MiniMenu::OBJ_OBJSTACK_ACTION;
constexpr jint MiniMenu::OBJ_NPC_ACTION;
constexpr jint MiniMenu::OBJ_LOC_ACTION;
constexpr jint MiniMenu::OBJ_OBJ_ACTION;
constexpr jint MiniMenu::OBJSTACK_ACTION_1;
constexpr jint MiniMenu::OBJSTACK_ACTION_2;
constexpr jint MiniMenu::LOC_ACTION_1;
constexpr jint MiniMenu::LOC_ACTION_2;
constexpr jint MiniMenu::LOC_ACTION_3;
constexpr jint MiniMenu::LOC_ACTION_4;
constexpr jint MiniMenu::LOC_ACTION_5;
constexpr jint MiniMenu::LOC_ACTION_EXAMINE;
constexpr jint MiniMenu::COMPONENT_ACTION_CLOSE;
constexpr jint MiniMenu::COMPONENT_OBJSTACK_ACTION;
constexpr jint MiniMenu::OBJ_IN_COMPONENT_ACTION_4;
constexpr jint MiniMenu::COMPONENT_LOC_ACTION;
constexpr jint MiniMenu::LOGOUT_ACTION_2;
constexpr jint MiniMenu::LOGOUT_ACTION;
constexpr jint MiniMenu::OBJ_IN_COMPONENT_ACTION_1;
constexpr jint MiniMenu::COMPONENT_PLAYER_ACTION;
constexpr jint MiniMenu::COMPONENT_OBJ_ACTION;
constexpr jint MiniMenu::COMPONENT_NPC_ACTION;
constexpr jint MiniMenu::OBJ_EXAMINE_IN_COMPONENT;
constexpr jint MiniMenu::UNKNOWN_13;
constexpr jint MiniMenu::UNKNOWN_22;
constexpr jint MiniMenu::UNKNOWN_48;
constexpr jint MiniMenu::UNKNOWN_12;
constexpr jint MiniMenu::UNKNOWN_36;
constexpr jint MiniMenu::UNKNOWN_6;
constexpr jint MiniMenu::UNKNOWN_24;
constexpr jint MiniMenu::UNKNOWN_7;
constexpr jint MiniMenu::UNKNOWN_8;
constexpr jint MiniMenu::UNKNOWN_11;
constexpr jint MiniMenu::UNKNOWN_32;
constexpr jint MiniMenu::UNKNOWN_21;
constexpr jint MiniMenu::UNKNOWN_9;
constexpr jint MiniMenu::UNKNOWN_1003;
constexpr jint MiniMenu::UNKNOWN_41;
constexpr jint MiniMenu::UNKNOWN_10;
constexpr jint MiniMenu::UNKNOWN_44;

MiniMenu::MiniMenu() {
}

MiniMenu::~MiniMenu() {
}

// client!va.a (IZILclient!be;)V
void MiniMenu::addComponentEntries(jint mouseY, jint mouseX, jvm::Ref<Component> component) {
    if (component->buttonType == 1) {
        MiniMenu::add(-1, INT64_C(0), JagString::EMPTY, 0, (jshort)8, component->option, component->id);
    }
    jvm::Ref<JagString> verb;
    if (component->buttonType == 2 && !MiniMenu::isTargeting) {
        verb = MiniMap::getTargetVerb(component);
        if (verb != nullptr) {
            MiniMenu::add(-1, INT64_C(0), JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::COLOR_GREEN, component->optionSuffix}), -1, (jshort)32, verb, component->id);
        }
    }
    if (component->buttonType == 3) {
        MiniMenu::add(-1, INT64_C(0), JagString::EMPTY, 0, (jshort)28, LocalizedText::CLOSE, component->id);
    }
    if (component->buttonType == 4) {
        MiniMenu::add(-1, INT64_C(0), JagString::EMPTY, 0, (jshort)59, component->option, component->id);
    }
    if (component->buttonType == 5) {
        MiniMenu::add(-1, INT64_C(0), JagString::EMPTY, 0, (jshort)51, component->option, component->id);
    }
    if (component->buttonType == 6 && Cs1ScriptRunner::pleaseWaitComponent == nullptr) {
        MiniMenu::add(-1, INT64_C(0), JagString::EMPTY, -1, (jshort)41, component->option, component->id);
    }
    jint row = 0;
    jint slotIndex = 0;
    if (component->type == 2) {
        slotIndex = 0;
        for (row = 0; row < component->baseHeight; row++) {
            for (jint col = 0; col < component->baseWidth; col++) {
                jint slotX = (component->invMarginX + 32) * col;
                jint slotY = (component->invMarginY + 32) * row;
                if (slotIndex < 20) {
                    slotY += component->invOffsetY[slotIndex];
                    slotX += component->invOffsetX[slotIndex];
                }
                if (mouseX >= slotX && slotY <= mouseY && slotX + 32 > mouseX && slotY + 32 > mouseY) {
                    InterfaceList::mouseOverInventoryInterface = component;
                    MiniMenu::clickedInventoryIndex = slotIndex;
                    if (component->objTypes[slotIndex] > 0) {
                        jvm::Ref<ServerActiveProperties> serverProps = InterfaceList::getServerActiveProperties(component);
                        jvm::Ref<ObjType> objType = ObjTypeList::get(component->objTypes[slotIndex] - 1);
                        if (MiniMenu::itemTargetMode == 1 && serverProps->isObjOpsEnabled()) {
                            if ((MiniMap::selectedComponentId != component->id) || (MiniMenu::selectedObjSlot != slotIndex)) {
                                MiniMenu::add(-1, (jlong)objType->id, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::selectedObjText, MiniMenu::ARROW_ORANGE, objType->name}), slotIndex, (jshort)40, LocalizedText::USE, component->id);
                            }
                        } else if (MiniMenu::isTargeting && serverProps->isObjOpsEnabled()) {
                            jvm::Ref<ParamType> paramType = MiniMenu::targetParamId == -1 ? jvm::Ref<ParamType>() : ParamTypeList::get(MiniMenu::targetParamId);
                            if ((MiniMenu::targetMask & 0x10) != 0 && ((paramType == nullptr) || (objType->getParam(paramType->defaultInt, MiniMenu::targetParamId) != paramType->defaultInt))) {
                                MiniMenu::add(MiniMenu::targetCursorId, (jlong)objType->id, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::targetOpBase, MiniMenu::ARROW_ORANGE, objType->name}), slotIndex, (jshort)3, MiniMenu::targetVerb, component->id);
                            }
                        } else {
                            jvm::JArray<jvm::Ref<JagString> > options = objType->iops;
                            if (MiniMenu::DEBUG_OPS) {
                                options = MiniMenu::annotateOps(options);
                            }
                            jint i = 0;
                            jbyte actionId = 0;
                            if (serverProps->isObjOpsEnabled()) {
                                for (i = 4; i >= 3; i--) {
                                    if (options != nullptr && options[i] != nullptr) {
                                        if (i == 3) {
                                            actionId = (jbyte)35;
                                        } else {
                                            actionId = (jbyte)58;
                                        }
                                        MiniMenu::add(-1, (jlong)objType->id, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::COLOR_ITEM_ORANGE, objType->name}), slotIndex, (jshort)actionId, options[i], component->id);
                                    }
                                }
                            }
                            if (serverProps->isObjUseEnabled()) {
                                MiniMenu::add(MiniMap::useCursor, (jlong)objType->id, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::COLOR_ITEM_ORANGE, objType->name}), slotIndex, (jshort)22, LocalizedText::USE, component->id);
                            }
                            if (serverProps->isObjOpsEnabled() && options != nullptr) {
                                for (i = 2; i >= 0; i--) {
                                    if (options[i] != nullptr) {
                                        actionId = (jbyte)0;
                                        if (i == 0) {
                                            actionId = (jbyte)47;
                                        }
                                        if (i == 1) {
                                            actionId = (jbyte)5;
                                        }
                                        if (i == 2) {
                                            actionId = (jbyte)43;
                                        }
                                        MiniMenu::add(-1, (jlong)objType->id, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::COLOR_ITEM_ORANGE, objType->name}), slotIndex, (jshort)actionId, options[i], component->id);
                                    }
                                }
                            }
                            options = component->invOptions;
                            if (MiniMenu::DEBUG_OPS) {
                                options = MiniMenu::annotateOps(options);
                            }
                            if (options != nullptr) {
                                for (i = 4; i >= 0; i--) {
                                    if (options[i] != nullptr) {
                                        actionId = (jbyte)0;
                                        if (i == 0) {
                                            actionId = (jbyte)25;
                                        }
                                        if (i == 1) {
                                            actionId = (jbyte)23;
                                        }
                                        if (i == 2) {
                                            actionId = (jbyte)48;
                                        }
                                        if (i == 3) {
                                            actionId = (jbyte)7;
                                        }
                                        if (i == 4) {
                                            actionId = (jbyte)13;
                                        }
                                        MiniMenu::add(-1, (jlong)objType->id, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::COLOR_ITEM_ORANGE, objType->name}), slotIndex, (jshort)actionId, options[i], component->id);
                                    }
                                }
                            }
                            MiniMenu::add(MiniMap::examineCursor, (jlong)objType->id, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::COLOR_ITEM_ORANGE, objType->name}), slotIndex, (jshort)1006, LocalizedText::EXAMINE, component->id);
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
    if (!MiniMenu::isTargeting) {
        for (slotIndex = 9; slotIndex >= 5; slotIndex--) {
            jvm::Ref<JagString> opText = InterfaceList::getOp(component, slotIndex);
            if (opText != nullptr) {
                MiniMenu::add(MiniMenu::getOpCursor(slotIndex, component), (jlong)(slotIndex + 1), component->optionBase, component->createdComponentId, (jshort)1003, opText, component->id);
            }
        }
        verb = MiniMap::getTargetVerb(component);
        if (verb != nullptr) {
            MiniMenu::add(-1, INT64_C(0), component->optionBase, component->createdComponentId, (jshort)32, verb, component->id);
        }
        for (row = 4; row >= 0; row--) {
            jvm::Ref<JagString> opText = InterfaceList::getOp(component, row);
            if (opText != nullptr) {
                MiniMenu::add(MiniMenu::getOpCursor(row, component), (jlong)(row + 1), component->optionBase, component->createdComponentId, (jshort)9, opText, component->id);
            }
        }
        if (InterfaceList::getServerActiveProperties(component)->isResumePauseButtonEnabled()) {
            MiniMenu::add(-1, INT64_C(0), JagString::EMPTY, component->createdComponentId, (jshort)41, LocalizedText::CONTINUE, component->id);
        }
    } else if (InterfaceList::getServerActiveProperties(component)->isUseTarget() && (MiniMenu::targetMask & 0x20) != 0) {
        MiniMenu::add(MiniMenu::targetCursorId, INT64_C(0), JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::targetOpBase, MiniMenu::ARROW_PLAIN, component->optionBase}), component->createdComponentId, (jshort)12, MiniMenu::targetVerb, component->id);
    }
}

// client!hj.a (IJBLclient!na;ISLclient!na;I)V
void MiniMenu::add(jint cursor, jlong key, jvm::Ref<JagString> opName, jint intArg1, jshort action, jvm::Ref<JagString> op, jint intArg2) {
    RT4_NOT_PORTED("MiniMenu.add(int, long, JagString, int, short, JagString, int)");
    /* Java:
    {
        if (Cs1ScriptRunner.isMenuOpen || size >= 500) {
            return;
        }
        ops[size] = op;
        opBases[size] = opName;
        cursors[size] = cursor == -1 ? defaultCursorId : cursor;
        actions[size] = action;
        keys[size] = key;
        intArgs1[size] = intArg1;
        intArgs2[size] = intArg2;
        PluginRepository.DrawMiniMenu(new MiniMenuEntry(size));
        size++;
    }
    */
}

// client!wl.b (I)V
void MiniMenu::sort() {
    jboolean sorted = false;
    while (!sorted) {
        sorted = true;
        for (jint i = 0; i < MiniMenu::size - 1; i++) {
            if ((MiniMenu::actions[i] < 1000 && MiniMenu::actions[i + 1] > 1000) || (MiniMenu::actions[i] > 7000 && MiniMenu::actions[i + 1] > MiniMenu::actions[i])) {
                jvm::Ref<JagString> swapOpBase = MiniMenu::opBases[i];
                sorted = false;
                MiniMenu::opBases[i] = MiniMenu::opBases[i + 1];
                MiniMenu::opBases[i + 1] = swapOpBase;
                jvm::Ref<JagString> swapOp = MiniMenu::ops[i];
                MiniMenu::ops[i] = MiniMenu::ops[i + 1];
                MiniMenu::ops[i + 1] = swapOp;
                jint swapIntArg1 = MiniMenu::intArgs1[i];
                MiniMenu::intArgs1[i] = MiniMenu::intArgs1[i + 1];
                MiniMenu::intArgs1[i + 1] = swapIntArg1;
                jint swapIntArg2 = MiniMenu::intArgs2[i];
                MiniMenu::intArgs2[i] = MiniMenu::intArgs2[i + 1];
                MiniMenu::intArgs2[i + 1] = swapIntArg2;
                jint swapCursor = MiniMenu::cursors[i];
                MiniMenu::cursors[i] = MiniMenu::cursors[i + 1];
                MiniMenu::cursors[i + 1] = swapCursor;
                jshort swapAction = MiniMenu::actions[i];
                MiniMenu::actions[i] = MiniMenu::actions[i + 1];
                MiniMenu::actions[i + 1] = swapAction;
                jlong swapKey = MiniMenu::keys[i];
                MiniMenu::keys[i] = MiniMenu::keys[i + 1];
                MiniMenu::keys[i + 1] = swapKey;
            }
        }
    }
}

// client!qe.b (II)V
void MiniMenu::remove(jint i) {
    MiniMenu::size--;
    if (MiniMenu::size == i) {
        return;
    }
    ArrayUtils::copy(jvm::CovariantArray<JagString>(MiniMenu::ops), i + 1, jvm::CovariantArray<JagString>(MiniMenu::ops), i, MiniMenu::size - i);
    ArrayUtils::copy(jvm::CovariantArray<JagString>(MiniMenu::opBases), i + 1, jvm::CovariantArray<JagString>(MiniMenu::opBases), i, MiniMenu::size - i);
    ArrayUtils::copy(MiniMenu::cursors, i + 1, MiniMenu::cursors, i, MiniMenu::size - i);
    ArrayUtils::copy(MiniMenu::actions, i + 1, MiniMenu::actions, i, MiniMenu::size - i);
    ArrayUtils::copy(MiniMenu::keys, i + 1, MiniMenu::keys, i, MiniMenu::size - i);
    ArrayUtils::copy(MiniMenu::intArgs1, i + 1, MiniMenu::intArgs1, i, MiniMenu::size - i);
    ArrayUtils::copy(MiniMenu::intArgs2, i + 1, MiniMenu::intArgs2, i, MiniMenu::size - i);
}

// client!wa.a (IZ)Lclient!na;
jvm::Ref<JagString> MiniMenu::getOp(jint i) {
    try {
        return MiniMenu::opBases[i]->length() > 0 ? JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::ops[i], LocalizedText::MINISEPARATOR, MiniMenu::opBases[i]}) : MiniMenu::ops[i];
    } catch (const jvm::NullPointerException&) {
        jint ui = 4;
        return JagString::EMPTY;
    }
}

// client!i.p (II)V
void MiniMenu::doAction(jint actionIndex) {
    RT4_NOT_PORTED("MiniMenu.doAction(int)");
    /* Java:
    {
        if (actionIndex < 0) {
            return;
        }
        int menuArg1 = intArgs1[actionIndex];
        int menuArg2 = intArgs2[actionIndex];
        int actionCode = actions[actionIndex];
        if (actionCode >= 2000) {
            actionCode -= 2000;
        }
        long key = keys[actionIndex];
        int keyInt = (int) keys[actionIndex];
        Player player;
        if (actionCode == PLAYER_FOLLOW_ACTION) {
            player = PlayerList.players[keyInt];
            if (player != null) {
                PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, player.movementQueueX[0], 1, 0, 2, player.movementQueueY[0], PlayerList.self.movementQueueX[0]);
                Cross.type = 2;
                Cross.milliseconds = 0;
                Cross.x = Mouse.clickX;
                Cross.y = Mouse.clickY;
                Protocol.outboundBuffer.p1isaac(71);
                Protocol.outboundBuffer.ip2add(keyInt);
            }
        }
        if (actionCode == LOC_ACTION_4) {
            PathFinder.findPathToLoc(key, menuArg2, menuArg1);
            Protocol.outboundBuffer.p1isaac(247);
            Protocol.outboundBuffer.ip2(Camera.originY + menuArg2);
            Protocol.outboundBuffer.ip2add(menuArg1 + Camera.originX);
            Protocol.outboundBuffer.p2(Integer.MAX_VALUE & (int) (key >>> 32));
        }
        if (actionCode == OBJ_OBJ_ACTION) {
            Protocol.outboundBuffer.p1isaac(27);
            Protocol.outboundBuffer.p2(selectedObjSlot);
            Protocol.outboundBuffer.ip4(menuArg2);
            Protocol.outboundBuffer.ip2(menuArg1);
            Protocol.outboundBuffer.ip4(MiniMap.selectedComponentId);
            Protocol.outboundBuffer.ip2add(selectedObjId);
            Protocol.outboundBuffer.ip2add(keyInt);
            itemInteractionTick = 0;
            pressedInventoryComponent = InterfaceList.getComponent(menuArg2);
            pressedSlotIndex = menuArg1;
        }
        Npc npc;
        if (actionCode == NPC_ACTION_4) {
            npc = NpcList.npcs[keyInt];
            if (npc != null) {
                PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, npc.movementQueueX[0], 1, 0, 2, npc.movementQueueY[0], PlayerList.self.movementQueueX[0]);
                Cross.x = Mouse.clickX;
                Cross.type = 2;
                Cross.milliseconds = 0;
                Cross.y = Mouse.clickY;
                Protocol.outboundBuffer.p1isaac(30);
                Protocol.outboundBuffer.p2(keyInt);
            }
        }
        if (actionCode == NPC_ACTION_1) {
            npc = NpcList.npcs[keyInt];
            if (npc != null) {
                PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, npc.movementQueueX[0], 1, 0, 2, npc.movementQueueY[0], PlayerList.self.movementQueueX[0]);
                Cross.x = Mouse.clickX;
                Cross.milliseconds = 0;
                Cross.type = 2;
                Cross.y = Mouse.clickY;
                Protocol.outboundBuffer.p1isaac(78);
                Protocol.outboundBuffer.ip2(keyInt);
            }
        }
        if (actionCode == UNKNOWN_44) {
            player = PlayerList.players[keyInt];
            if (player != null) {
                PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, player.movementQueueX[0], 1, 0, 2, player.movementQueueY[0], PlayerList.self.movementQueueX[0]);
                Cross.x = Mouse.clickX;
                Cross.type = 2;
                Cross.y = Mouse.clickY;
                Cross.milliseconds = 0;
                Protocol.outboundBuffer.p1isaac(133);
                Protocol.outboundBuffer.ip2(keyInt);
            }
        }
        if (actionCode == OBJ_ACTION_5) {
            Protocol.outboundBuffer.p1isaac(135);
            Protocol.outboundBuffer.p2add(keyInt);
            Protocol.outboundBuffer.p2add(menuArg1);
            Protocol.outboundBuffer.mp4(menuArg2);
            itemInteractionTick = 0;
            pressedInventoryComponent = InterfaceList.getComponent(menuArg2);
            pressedSlotIndex = menuArg1;
        }
        if (actionCode == LOC_ACTION_1) {
            PathFinder.findPathToLoc(key, menuArg2, menuArg1);
            Protocol.outboundBuffer.p1isaac(254);
            Protocol.outboundBuffer.ip2(menuArg1 + Camera.originX);
            Protocol.outboundBuffer.p2add((int) (key >>> 32) & Integer.MAX_VALUE);
            Protocol.outboundBuffer.p2(menuArg2 + Camera.originY);
        }
        if (actionCode == COMPONENT_ACTION_CLOSE) {
            ClientProt.closeWidget();
        }
        if (actionCode == COMPONENT_NPC_ACTION) {
            npc = NpcList.npcs[keyInt];
            if (npc != null) {
                PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, npc.movementQueueX[0], 1, 0, 2, npc.movementQueueY[0], PlayerList.self.movementQueueX[0]);
                Cross.x = Mouse.clickX;
                Cross.type = 2;
                Cross.milliseconds = 0;
                Cross.y = Mouse.clickY;
                Protocol.outboundBuffer.p1isaac(239);
                Protocol.outboundBuffer.ip4(targetInterfaceId);
                Protocol.outboundBuffer.p2add(targetChildId);
                Protocol.outboundBuffer.ip2add(keyInt);
            }
        }
        boolean pathFound;
        if (actionCode == OBJSTACK_ACTION_1) {
            if (client.game == 1) {
                PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, menuArg1, 1, 0, 2, menuArg2, PlayerList.self.movementQueueX[0]);
            } else {
                pathFound = PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 0, false, 0, menuArg1, 0, 0, 2, menuArg2, PlayerList.self.movementQueueX[0]);
                if (!pathFound) {
                    PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, menuArg1, 1, 0, 2, menuArg2, PlayerList.self.movementQueueX[0]);
                }
            }
            Cross.x = Mouse.clickX;
            Cross.milliseconds = 0;
            Cross.type = 2;
            Cross.y = Mouse.clickY;
            Protocol.outboundBuffer.p1isaac(66);
            Protocol.outboundBuffer.ip2(Camera.originX + menuArg1);
            Protocol.outboundBuffer.p2(keyInt);
            Protocol.outboundBuffer.ip2add(menuArg2 + Camera.originY);
        }
        if (actionCode == LOC_ACTION_5) {
            PathFinder.findPathToLoc(key, menuArg2, menuArg1);
            Protocol.outboundBuffer.p1isaac(170);
            Protocol.outboundBuffer.ip2add(Integer.MAX_VALUE & (int) (key >>> 32));
            Protocol.outboundBuffer.ip2add(menuArg1 + Camera.originX);
            Protocol.outboundBuffer.ip2add(menuArg2 + Camera.originY);
        }
        if (actionCode == OBJ_EXAMINE) {
            Cross.type = 2;
            Cross.x = Mouse.clickX;
            Cross.y = Mouse.clickY;
            Cross.milliseconds = 0;
            Protocol.outboundBuffer.p1isaac(92);
            Protocol.outboundBuffer.ip2add(keyInt);
        }
        Component component;
        if (actionCode == OBJ_EXAMINE_IN_COMPONENT) {
            component = InterfaceList.getComponent(menuArg2);
            if (component == null || component.objCounts[menuArg1] < 100000) {
                Protocol.outboundBuffer.p1isaac(92);
                Protocol.outboundBuffer.ip2add(keyInt);
            } else {
                Chat.add(JagString.EMPTY, 0, JagString.concatenate(new JagString[]{JagString.parseInt(component.objCounts[menuArg1]), QUANTITY_SEPARATOR, ObjTypeList.get(keyInt).name}));
            }
            itemInteractionTick = 0;
            pressedInventoryComponent = InterfaceList.getComponent(menuArg2);
            pressedSlotIndex = menuArg1;
        }
        if (actionCode == WALK_HERE) {
            if (keyInt == 0) {
                if (API.IsRoofVisibilityActive()) {
                    API.ClearDestinationRoofTarget();
                }
                setWalkDestination(Player.plane, menuArg1, menuArg2);
            } else if (keyInt == 1) {
                if (LoginManager.staffModLevel > 0 && Keyboard.pressedKeys[Keyboard.KEY_CTRL] && Keyboard.pressedKeys[Keyboard.KEY_SHIFT]) {
                    Cheat.teleport(Camera.originX + menuArg1, Camera.originY + menuArg2, Player.plane);
                } else if (PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 0, true, 0, menuArg1, 0, 0, 1, menuArg2, PlayerList.self.movementQueueX[0])) {
                    if (API.IsRoofVisibilityActive()) {
                        API.SetDestinationRoofTarget(menuArg1, menuArg2);
                    }
                    Protocol.outboundBuffer.p1(InterfaceList.clickOffsetX);
                    Protocol.outboundBuffer.p1(clickOffsetY);
                    Protocol.outboundBuffer.p2((int) Camera.yawTarget);
                    Protocol.outboundBuffer.p1(57);
                    Protocol.outboundBuffer.p1(MiniMap.compassAngleOffset);
                    Protocol.outboundBuffer.p1(MiniMap.zoomOffset);
                    Protocol.outboundBuffer.p1(89);
                    Protocol.outboundBuffer.p2(PlayerList.self.xFine);
                    Protocol.outboundBuffer.p2(PlayerList.self.yFine);
                    Protocol.outboundBuffer.p1(PathFinder.approximateDestination);
                    Protocol.outboundBuffer.p1(63);
                }
            }
        }
        if (actionCode == NPC_EXAMINE) {
            Cross.milliseconds = 0;
            Cross.type = 2;
            Cross.y = Mouse.clickY;
            Cross.x = Mouse.clickX;
            npc = NpcList.npcs[keyInt];
            if (npc != null) {
                NpcType npcType = npc.type;
                if (npcType.multiNpcs != null) {
                    npcType = npcType.getMultiNpc();
                }
                if (npcType != null) {
                    Protocol.outboundBuffer.p1isaac(72);
                    Protocol.outboundBuffer.p2(npcType.id);
                }
            }
        }
        if (actionCode == OBJ_ACTION_1) {
            Protocol.outboundBuffer.p1isaac(156);
            Protocol.outboundBuffer.ip2add(menuArg1);
            Protocol.outboundBuffer.p2add(keyInt);
            Protocol.outboundBuffer.ip4(menuArg2);
            itemInteractionTick = 0;
            pressedInventoryComponent = InterfaceList.getComponent(menuArg2);
            pressedSlotIndex = menuArg1;
        }
        if (actionCode == COMPONENT_OBJ_ACTION) {
            Protocol.outboundBuffer.p1isaac(253);
            Protocol.outboundBuffer.ip4(targetInterfaceId);
            Protocol.outboundBuffer.ip2add(menuArg1);
            Protocol.outboundBuffer.ip4(menuArg2);
            Protocol.outboundBuffer.p2add(keyInt);
            Protocol.outboundBuffer.ip2(targetChildId);
            itemInteractionTick = 0;
            pressedInventoryComponent = InterfaceList.getComponent(menuArg2);
            pressedSlotIndex = menuArg1;
        }
        if (actionCode == UNKNOWN_10) {
            player = PlayerList.players[keyInt];
            if (player != null) {
                PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, player.movementQueueX[0], 1, 0, 2, player.movementQueueY[0], PlayerList.self.movementQueueX[0]);
                Cross.type = 2;
                Cross.y = Mouse.clickY;
                Cross.x = Mouse.clickX;
                Cross.milliseconds = 0;
                Protocol.outboundBuffer.p1isaac(4);
                Protocol.outboundBuffer.ip2(keyInt);
            }
        }
        if (actionCode == UNKNOWN_41 && Cs1ScriptRunner.pleaseWaitComponent == null) {
            sendComponentClickPacket(menuArg1, menuArg2);
            Cs1ScriptRunner.pleaseWaitComponent = InterfaceList.getComponent(menuArg2, menuArg1);
            InterfaceList.redraw(Cs1ScriptRunner.pleaseWaitComponent);
        }
        if (actionCode == LOC_ACTION_3) {
            PathFinder.findPathToLoc(key, menuArg2, menuArg1);
            Protocol.outboundBuffer.p1isaac(84);
            Protocol.outboundBuffer.ip2add(Integer.MAX_VALUE & (int) (key >>> 32));
            Protocol.outboundBuffer.ip2add(Camera.originY + menuArg2);
            Protocol.outboundBuffer.ip2(menuArg1 + Camera.originX);
        }
        if (actionCode == OBJ_OPERATE_ACTION) {
            Protocol.outboundBuffer.p1isaac(206);
            Protocol.outboundBuffer.p2add(keyInt);
            Protocol.outboundBuffer.ip2(menuArg1);
            Protocol.outboundBuffer.ip4(menuArg2);
            itemInteractionTick = 0;
            pressedInventoryComponent = InterfaceList.getComponent(menuArg2);
            pressedSlotIndex = menuArg1;
        }
        if (actionCode == OBJ_LOC_ACTION && PathFinder.findPathToLoc(key, menuArg2, menuArg1)) {
            Protocol.outboundBuffer.p1isaac(134);
            Protocol.outboundBuffer.p2add(Camera.originX + menuArg1);
            Protocol.outboundBuffer.p2(selectedObjId);
            Protocol.outboundBuffer.ip2(menuArg2 + Camera.originY);
            Protocol.outboundBuffer.p2(selectedObjSlot);
            Protocol.outboundBuffer.mp4(MiniMap.selectedComponentId);
            Protocol.outboundBuffer.p2add((int) (key >>> 32) & Integer.MAX_VALUE);
        }
        if (actionCode == PLAYER_REQ_ASSIST_ACTION) {
            player = PlayerList.players[keyInt];
            if (player != null) {
                PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, player.movementQueueX[0], 1, 0, 2, player.movementQueueY[0], PlayerList.self.movementQueueX[0]);
                Cross.milliseconds = 0;
                Cross.type = 2;
                Cross.y = Mouse.clickY;
                Cross.x = Mouse.clickX;
                Protocol.outboundBuffer.p1isaac(114);
                Protocol.outboundBuffer.ip2add(keyInt);
            }
        }
        if (actionCode == UNKNOWN_9 || actionCode == UNKNOWN_1003) {
            ClientProt.sendButtonClick(opBases[actionIndex], menuArg1, keyInt, menuArg2);
        }
        if (actionCode == OBJ_EQUIP_ACTION) {
            Protocol.outboundBuffer.p1isaac(55);
            Protocol.outboundBuffer.ip2(keyInt);
            Protocol.outboundBuffer.p2add(menuArg1);
            Protocol.outboundBuffer.imp4(menuArg2);
            itemInteractionTick = 0;
            pressedInventoryComponent = InterfaceList.getComponent(menuArg2);
            pressedSlotIndex = menuArg1;
        }
        if (actionCode == UNKNOWN_21) {
            if (client.game == 1) {
                PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, menuArg1, 1, 0, 2, menuArg2, PlayerList.self.movementQueueX[0]);
            } else {
                pathFound = PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 0, false, 0, menuArg1, 0, 0, 2, menuArg2, PlayerList.self.movementQueueX[0]);
                if (!pathFound) {
                    PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, menuArg1, 1, 0, 2, menuArg2, PlayerList.self.movementQueueX[0]);
                }
            }
            Cross.type = 2;
            Cross.x = Mouse.clickX;
            Cross.milliseconds = 0;
            Cross.y = Mouse.clickY;
            Protocol.outboundBuffer.p1isaac(228);
            Protocol.outboundBuffer.p2(keyInt);
            Protocol.outboundBuffer.ip2(Camera.originX + menuArg1);
            Protocol.outboundBuffer.ip2add(Camera.originY + menuArg2);
        }
        if (actionCode == NPC_ACTION_3) {
            npc = NpcList.npcs[keyInt];
            if (npc != null) {
                PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, npc.movementQueueX[0], 1, 0, 2, npc.movementQueueY[0], PlayerList.self.movementQueueX[0]);
                Cross.type = 2;
                Cross.milliseconds = 0;
                Cross.y = Mouse.clickY;
                Cross.x = Mouse.clickX;
                Protocol.outboundBuffer.p1isaac(148);
                Protocol.outboundBuffer.p2add(keyInt);
            }
        }
        if (actionCode == UNKNOWN_32) {
            component = InterfaceList.getComponent(menuArg2, menuArg1);
            if (component != null) {
                cancelTargeting();
                ServerActiveProperties serverProps = InterfaceList.getServerActiveProperties(component);
                startTargeting(menuArg2, menuArg1, serverProps.getTargetMask(), serverProps.targetParam, component.targetCursor, component.defaultTargetCursor);
                itemTargetMode = 0;
                targetVerb = MiniMap.getTargetVerb(component);
                if (targetVerb == null) {
                    targetVerb = NULL_TEXT;
                }
                if (component.if3) {
                    targetOpBase = JagString.concatenate(new JagString[]{component.optionBase, COLOR_WHITE});
                } else {
                    targetOpBase = JagString.concatenate(new JagString[]{COLOR_GREEN, component.optionSuffix, COLOR_WHITE});
                }
            }
            return;
        }
        if (actionCode == PLAYER_ACTION_TRADE) {
            player = PlayerList.players[keyInt];
            if (player != null) {
                PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, player.movementQueueX[0], 1, 0, 2, player.movementQueueY[0], PlayerList.self.movementQueueX[0]);
                Cross.y = Mouse.clickY;
                Cross.milliseconds = 0;
                Cross.type = 2;
                Cross.x = Mouse.clickX;
                Protocol.outboundBuffer.p1isaac(180);
                Protocol.outboundBuffer.ip2add(keyInt);
            }
        }
        if (actionCode == OBJ_ACTION_4) {
            Protocol.outboundBuffer.p1isaac(161);
            Protocol.outboundBuffer.ip4(menuArg2);
            Protocol.outboundBuffer.ip2add(keyInt);
            Protocol.outboundBuffer.ip2add(menuArg1);
            itemInteractionTick = 0;
            pressedInventoryComponent = InterfaceList.getComponent(menuArg2);
            pressedSlotIndex = menuArg1;
        }
        if (actionCode == COMPONENT_PLAYER_ACTION) {
            player = PlayerList.players[keyInt];
            if (player != null) {
                PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, player.movementQueueX[0], 1, 0, 2, player.movementQueueY[0], PlayerList.self.movementQueueX[0]);
                Cross.milliseconds = 0;
                Cross.type = 2;
                Cross.x = Mouse.clickX;
                Cross.y = Mouse.clickY;
                Protocol.outboundBuffer.p1isaac(195);
                Protocol.outboundBuffer.p2add(targetChildId);
                Protocol.outboundBuffer.ip4(targetInterfaceId);
                Protocol.outboundBuffer.ip2add(keyInt);
            }
        }
        if (actionCode == PLAYER_ACTION_BLOCK) {
            if (client.game == 1) {
                PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, menuArg1, 1, 0, 2, menuArg2, PlayerList.self.movementQueueX[0]);
            } else {
                pathFound = PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 0, false, 0, menuArg1, 0, 0, 2, menuArg2, PlayerList.self.movementQueueX[0]);
                if (!pathFound) {
                    PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, menuArg1, 1, 0, 2, menuArg2, PlayerList.self.movementQueueX[0]);
                }
            }
            Cross.x = Mouse.clickX;
            Cross.type = 2;
            Cross.y = Mouse.clickY;
            Cross.milliseconds = 0;
            Protocol.outboundBuffer.p1isaac(109);
            Protocol.outboundBuffer.ip2(menuArg2 + Camera.originY);
            Protocol.outboundBuffer.p2(menuArg1 + Camera.originX);
            Protocol.outboundBuffer.ip2add(keyInt);
        }
        if (actionCode == OBJ_IN_COMPONENT_ACTION_1) {
            Protocol.outboundBuffer.p1isaac(81);
            Protocol.outboundBuffer.p2add(menuArg1);
            Protocol.outboundBuffer.p2(keyInt);
            Protocol.outboundBuffer.imp4(menuArg2);
            itemInteractionTick = 0;
            pressedInventoryComponent = InterfaceList.getComponent(menuArg2);
            pressedSlotIndex = menuArg1;
        }
        if (actionCode == NPC_ACTION_5) {
            npc = NpcList.npcs[keyInt];
            if (npc != null) {
                PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, npc.movementQueueX[0], 1, 0, 2, npc.movementQueueY[0], PlayerList.self.movementQueueX[0]);
                Cross.y = Mouse.clickY;
                Cross.type = 2;
                Cross.x = Mouse.clickX;
                Cross.milliseconds = 0;
                Protocol.outboundBuffer.p1isaac(218);
                Protocol.outboundBuffer.ip2(keyInt);
            }
        }
        int varpIndex;
        if (actionCode == LOGOUT_ACTION) {
            Protocol.outboundBuffer.p1isaac(10);
            Protocol.outboundBuffer.p4(menuArg2);
            component = InterfaceList.getComponent(menuArg2);
            if (component.cs1Scripts != null && component.cs1Scripts[0][0] == 5) {
                varpIndex = component.cs1Scripts[0][1];
                if (VarpDomain.activeVarps[varpIndex] != component.cs1ComparisonOperands[0]) {
                    VarpDomain.activeVarps[varpIndex] = component.cs1ComparisonOperands[0];
                    VarpDomain.refreshMagicVarp(varpIndex);
                }
            }
        }
        if (actionCode == OBJ_NPC_ACTION) {
            npc = NpcList.npcs[keyInt];
            if (npc != null) {
                PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, npc.movementQueueX[0], 1, 0, 2, npc.movementQueueY[0], PlayerList.self.movementQueueX[0]);
                Cross.type = 2;
                Cross.milliseconds = 0;
                Cross.y = Mouse.clickY;
                Cross.x = Mouse.clickX;
                Protocol.outboundBuffer.p1isaac(115);
                Protocol.outboundBuffer.mp4(MiniMap.selectedComponentId);
                Protocol.outboundBuffer.ip2(selectedObjSlot);
                Protocol.outboundBuffer.ip2(keyInt);
                Protocol.outboundBuffer.ip2add(selectedObjId);
            }
        }
        if (actionCode == LOGOUT_ACTION_2) {
            Protocol.outboundBuffer.p1isaac(10);
            Protocol.outboundBuffer.p4(menuArg2);
            component = InterfaceList.getComponent(menuArg2);
            if (component.cs1Scripts != null && component.cs1Scripts[0][0] == 5) {
                varpIndex = component.cs1Scripts[0][1];
                VarpDomain.activeVarps[varpIndex] = 1 - VarpDomain.activeVarps[varpIndex];
                VarpDomain.refreshMagicVarp(varpIndex);
            }
        }
        if (actionCode == OBJ_OBJSTACK_ACTION) {
            pathFound = PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 0, false, 0, menuArg1, 0, 0, 2, menuArg2, PlayerList.self.movementQueueX[0]);
            if (!pathFound) {
                PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, menuArg1, 1, 0, 2, menuArg2, PlayerList.self.movementQueueX[0]);
            }
            Cross.x = Mouse.clickX;
            Cross.milliseconds = 0;
            Cross.y = Mouse.clickY;
            Cross.type = 2;
            Protocol.outboundBuffer.p1isaac(101);
            Protocol.outboundBuffer.ip2add(menuArg1 + Camera.originX);
            Protocol.outboundBuffer.ip2(selectedObjSlot);
            Protocol.outboundBuffer.ip2(selectedObjId);
            Protocol.outboundBuffer.ip2(keyInt);
            Protocol.outboundBuffer.ip2add(Camera.originY + menuArg2);
            Protocol.outboundBuffer.mp4(MiniMap.selectedComponentId);
        }
        if (actionCode == LOC_ACTION_EXAMINE) {
            Cross.milliseconds = 0;
            Cross.x = Mouse.clickX;
            Cross.type = 2;
            Cross.y = Mouse.clickY;
            Protocol.outboundBuffer.p1isaac(94);
            Protocol.outboundBuffer.ip2add(keyInt);
        }
        if (actionCode == UNKNOWN_11) {
            if (keyInt == 0) {
                minimapWalkState = 1;
                setWalkDestination(Player.plane, menuArg1, menuArg2);
            } else if (keyInt == 1) {
                Protocol.outboundBuffer.p1isaac(131);
                Protocol.outboundBuffer.mp4(targetInterfaceId);
                Protocol.outboundBuffer.p2add(Camera.originX + menuArg1);
                Protocol.outboundBuffer.ip2add(targetChildId);
                Protocol.outboundBuffer.p2add(menuArg2 + Camera.originY);
            }
        }
        if (actionCode == UNKNOWN_8) {
            component = InterfaceList.getComponent(menuArg2);
            boolean shouldSend = true;
            if (component.clientCode > 0) {
                shouldSend = handleSpecialButtonAction(component);
            }
            if (shouldSend) {
                Protocol.outboundBuffer.p1isaac(10);
                Protocol.outboundBuffer.p4(menuArg2);
            }
        }
        if (actionCode == OBJ_PLAYER_ACTION) {
            player = PlayerList.players[keyInt];
            if (player != null) {
                PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, player.movementQueueX[0], 1, 0, 2, player.movementQueueY[0], PlayerList.self.movementQueueX[0]);
                Cross.milliseconds = 0;
                Cross.y = Mouse.clickY;
                Cross.type = 2;
                Cross.x = Mouse.clickX;
                Protocol.outboundBuffer.p1isaac(248);
                Protocol.outboundBuffer.ip2add(keyInt);
                Protocol.outboundBuffer.p2(selectedObjId);
                Protocol.outboundBuffer.p2(selectedObjSlot);
                Protocol.outboundBuffer.mp4(MiniMap.selectedComponentId);
            }
        }
        if (actionCode == UNKNOWN_7) {
            Protocol.outboundBuffer.p1isaac(85);
            Protocol.outboundBuffer.imp4(menuArg2);
            Protocol.outboundBuffer.p2(menuArg1);
            Protocol.outboundBuffer.p2add(keyInt);
            itemInteractionTick = 0;
            pressedInventoryComponent = InterfaceList.getComponent(menuArg2);
            pressedSlotIndex = menuArg1;
        }
        if (actionCode == UNKNOWN_24) {
            if (client.game == 1) {
                PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, menuArg1, 1, 0, 2, menuArg2, PlayerList.self.movementQueueX[0]);
            } else {
                pathFound = PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 0, false, 0, menuArg1, 0, 0, 2, menuArg2, PlayerList.self.movementQueueX[0]);
                if (!pathFound) {
                    PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, menuArg1, 1, 0, 2, menuArg2, PlayerList.self.movementQueueX[0]);
                }
            }
            Cross.type = 2;
            Cross.y = Mouse.clickY;
            Cross.x = Mouse.clickX;
            Cross.milliseconds = 0;
            Protocol.outboundBuffer.p1isaac(48);
            Protocol.outboundBuffer.p2add(menuArg1 + Camera.originX);
            Protocol.outboundBuffer.ip2add(keyInt);
            Protocol.outboundBuffer.ip2(Camera.originY + menuArg2);
        }
        if (actionCode == COMPONENT_LOC_ACTION && PathFinder.findPathToLoc(key, menuArg2, menuArg1)) {
            Protocol.outboundBuffer.p1isaac(233);
            Protocol.outboundBuffer.ip2add(menuArg2 + Camera.originY);
            Protocol.outboundBuffer.p2add(Camera.originX + menuArg1);
            Protocol.outboundBuffer.ip2add(targetChildId);
            Protocol.outboundBuffer.imp4(targetInterfaceId);
            Protocol.outboundBuffer.p2add((int) (key >>> 32) & Integer.MAX_VALUE);
        }
        if (actionCode == UNKNOWN_13) {
            Protocol.outboundBuffer.p1isaac(6);
            Protocol.outboundBuffer.p4(menuArg2);
            Protocol.outboundBuffer.p2add(menuArg1);
            Protocol.outboundBuffer.ip2(keyInt);
            itemInteractionTick = 0;
            pressedInventoryComponent = InterfaceList.getComponent(menuArg2);
            pressedSlotIndex = menuArg1;
        }
        if (actionCode == PLAYER_ACTION_5) {
            player = PlayerList.players[keyInt];
            if (player != null) {
                PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, player.movementQueueX[0], 1, 0, 2, player.movementQueueY[0], PlayerList.self.movementQueueX[0]);
                Cross.type = 2;
                Cross.y = Mouse.clickY;
                Cross.x = Mouse.clickX;
                Cross.milliseconds = 0;
                Protocol.outboundBuffer.p1isaac(175);
                Protocol.outboundBuffer.p2add(keyInt);
            }
        }
        if (actionCode == UNKNOWN_22) {
            cancelTargeting();
            component = InterfaceList.getComponent(menuArg2);
            MiniMap.selectedComponentId = menuArg2;
            selectedObjSlot = menuArg1;
            itemTargetMode = 1;
            selectedObjId = keyInt;
            InterfaceList.redraw(component);
            selectedObjText = JagString.concatenate(new JagString[]{COLOR_ITEM_ORANGE, ObjTypeList.get(keyInt).name, COLOR_WHITE});
            if (selectedObjText == null) {
                selectedObjText = NULL;
            }
            return;
        }
        if (actionCode == LOC_ACTION_2) {
            PathFinder.findPathToLoc(key, menuArg2, menuArg1);
            Protocol.outboundBuffer.p1isaac(194);
            Protocol.outboundBuffer.ip2add(menuArg2 + Camera.originY);
            Protocol.outboundBuffer.ip2(Camera.originX + menuArg1);
            Protocol.outboundBuffer.p2((int) (key >>> 32) & Integer.MAX_VALUE);
        }
        if (actionCode == UNKNOWN_48) {
            Protocol.outboundBuffer.p1isaac(154);
            Protocol.outboundBuffer.ip2(menuArg1);
            Protocol.outboundBuffer.imp4(menuArg2);
            Protocol.outboundBuffer.ip2add(keyInt);
            itemInteractionTick = 0;
            pressedInventoryComponent = InterfaceList.getComponent(menuArg2);
            pressedSlotIndex = menuArg1;
        }
        if (actionCode == PLAYER_ACTION_1) {
            player = PlayerList.players[keyInt];
            if (player != null) {
                PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, player.movementQueueX[0], 1, 0, 2, player.movementQueueY[0], PlayerList.self.movementQueueX[0]);
                Cross.milliseconds = 0;
                Cross.x = Mouse.clickX;
                Cross.y = Mouse.clickY;
                Cross.type = 2;
                Protocol.outboundBuffer.p1isaac(68);
                Protocol.outboundBuffer.ip2add(keyInt);
            }
        }
        if (actionCode == OBJ_IN_COMPONENT_ACTION_4) {
            Protocol.outboundBuffer.p1isaac(153);
            Protocol.outboundBuffer.ip4(menuArg2);
            Protocol.outboundBuffer.ip2(menuArg1);
            Protocol.outboundBuffer.ip2(keyInt);
            itemInteractionTick = 0;
            pressedInventoryComponent = InterfaceList.getComponent(menuArg2);
            pressedSlotIndex = menuArg1;
        }
        if (actionCode == COMPONENT_OBJSTACK_ACTION) {
            pathFound = PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 0, false, 0, menuArg1, 0, 0, 2, menuArg2, PlayerList.self.movementQueueX[0]);
            if (!pathFound) {
                PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, menuArg1, 1, 0, 2, menuArg2, PlayerList.self.movementQueueX[0]);
            }
            Cross.y = Mouse.clickY;
            Cross.x = Mouse.clickX;
            Cross.type = 2;
            Cross.milliseconds = 0;
            Protocol.outboundBuffer.p1isaac(73);
            Protocol.outboundBuffer.imp4(targetInterfaceId);
            Protocol.outboundBuffer.p2(Camera.originY + menuArg2);
            Protocol.outboundBuffer.ip2add(keyInt);
            Protocol.outboundBuffer.ip2add(menuArg1 + Camera.originX);
            Protocol.outboundBuffer.ip2(targetChildId);
        }
        if (actionCode == UNKNOWN_12) {
            Protocol.outboundBuffer.p1isaac(82);
            Protocol.outboundBuffer.p2(targetChildId);
            Protocol.outboundBuffer.imp4(menuArg2);
            Protocol.outboundBuffer.p4(targetInterfaceId);
            Protocol.outboundBuffer.ip2add(menuArg1);
        }
        if (actionCode == UNKNOWN_36) {
            if (keyInt == 0) {
                Protocol.viewportWalkState = 1;
                setWalkDestination(Player.plane, menuArg1, menuArg2);
            } else if (LoginManager.staffModLevel > 0 && Keyboard.pressedKeys[Keyboard.KEY_CTRL] && Keyboard.pressedKeys[Keyboard.KEY_SHIFT]) {
                Cheat.teleport(menuArg1 + Camera.originX, Camera.originY - -menuArg2, Player.plane);
            } else {
                Protocol.outboundBuffer.p1isaac(179);
                Protocol.outboundBuffer.p2(menuArg2 + Camera.originY);
                Protocol.outboundBuffer.p2(menuArg1 + Camera.originX);
            }
        }
        if (actionCode == UNKNOWN_6) {
            player = PlayerList.players[keyInt];
            if (player != null) {
                PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, player.movementQueueX[0], 1, 0, 2, player.movementQueueY[0], PlayerList.self.movementQueueX[0]);
                Cross.y = Mouse.clickY;
                Cross.milliseconds = 0;
                Cross.type = 2;
                Cross.x = Mouse.clickX;
                Protocol.outboundBuffer.p1isaac(106);
                Protocol.outboundBuffer.p2(keyInt);
            }
        }
        if (actionCode == OBJSTACK_ACTION_2) {
            if (client.game == 1) {
                PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, menuArg1, 1, 0, 2, menuArg2, PlayerList.self.movementQueueX[0]);
            } else {
                pathFound = PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 0, false, 0, menuArg1, 0, 0, 2, menuArg2, PlayerList.self.movementQueueX[0]);
                if (!pathFound) {
                    PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, menuArg1, 1, 0, 2, menuArg2, PlayerList.self.movementQueueX[0]);
                }
            }
            Cross.y = Mouse.clickY;
            Cross.milliseconds = 0;
            Cross.x = Mouse.clickX;
            Cross.type = 2;
            Protocol.outboundBuffer.p1isaac(33);
            Protocol.outboundBuffer.p2(keyInt);
            Protocol.outboundBuffer.p2(Camera.originX + menuArg1);
            Protocol.outboundBuffer.ip2(Camera.originY + menuArg2);
        }
        if (actionCode == NPC_ACTION_2) {
            npc = NpcList.npcs[keyInt];
            if (npc != null) {
                PathFinder.findPath(PlayerList.self.movementQueueY[0], 0, 1, false, 0, npc.movementQueueX[0], 1, 0, 2, npc.movementQueueY[0], PlayerList.self.movementQueueX[0]);
                Cross.x = Mouse.clickX;
                Cross.milliseconds = 0;
                Cross.y = Mouse.clickY;
                Cross.type = 2;
                Protocol.outboundBuffer.p1isaac(3);
                Protocol.outboundBuffer.ip2add(keyInt);
            }
        }
        if (actionCode >= 7990 && actionCode <= 7999) {
            int index = actionCode - 7990;
            API.miniMenuCustomActions[index].run();
        }
        if (itemTargetMode != 0) {
            itemTargetMode = 0;
            InterfaceList.redraw(InterfaceList.getComponent(MiniMap.selectedComponentId));
        }
        if (isTargeting) {
            cancelTargeting();
        }
        if (pressedInventoryComponent != null && itemInteractionTick == 0) {
            InterfaceList.redraw(pressedInventoryComponent);
        }
    }
    */
}

// client!jj.a (IBI)Lclient!na;
jvm::Ref<JagString> MiniMenu::getCombatLevelColor(jint otherLevel, jint selfLevel) {
    jint delta = selfLevel - otherLevel;
    if (delta < -9) {
        return MiniMenu::COLOR_RED;
    } else if (delta < -6) {
        return MiniMenu::COLOR_LIGHT_RED;
    } else if (delta < -3) {
        return MiniMenu::COLOR_ORANGE;
    } else if (delta < 0) {
        return MiniMenu::COLOR_LIGHT_ORANGE;
    } else if (delta > 9) {
        return MiniMenu::COLOR_GREEN;
    } else if (delta > 6) {
        return MiniMenu::COLOR_LIGHT_GREEN;
    } else if (delta <= 3) {
        return delta > 0 ? MiniMenu::COLOR_YELLOW_GREEN : MiniMenu::COLOR_YELLOW;
    } else {
        return MiniMenu::COLOR_BRIGHT_GREEN;
    }
}

// client!ob.a (IIIIIIB)V
void MiniMenu::addEntries(jint screenY, jint width, jint height, jint screenX, jint mouseY, jint mouseX) {
    jint i = 0;
    jint x = 0;
    if (MiniMenu::itemTargetMode == 0) {
        jint upperY = Rasteriser::screenUpperY;
        i = Rasteriser::screenLowerY;
        jint upperX = Rasteriser::screenUpperX;
        jint lowerX = Rasteriser::screenLowerX;
        jint worldX = jvm::idiv((mouseX - screenX) * (upperX - lowerX), width) + lowerX;
        x = i + jvm::idiv((upperY - i) * (mouseY - screenY), height);
        if (MiniMenu::isTargeting && (MiniMenu::targetMask & 0x40) != 0) {
            jvm::Ref<Component> targetComponent = InterfaceList::getComponent(MiniMenu::targetInterfaceId, MiniMenu::targetChildId);
            if (targetComponent == nullptr) {
                MiniMenu::cancelTargeting();
            } else {
                MiniMenu::add(MiniMenu::targetCursorId, INT64_C(0), MiniMenu::ARROW_SUFFIX, worldX, (jshort)11, MiniMenu::targetVerb, x);
            }
        } else {
            if (client::game == 1) {
                MiniMenu::add(-1, INT64_C(0), JagString::EMPTY, worldX, (jshort)36, LocalizedText::FACEHERE, x);
            }
            MiniMenu::add(-1, INT64_C(0), JagString::EMPTY, worldX, (jshort)60, MiniMenu::walkText, x);
        }
    }
    jlong lastKey = INT64_C(-1);
    for (i = 0; i < MiniMenu::pickResultCount; i++) {
        jlong pickKey = Model::pickResults[i];
        x = (jint)pickKey & 0x7F;
        jint entityType = ((jint)pickKey >> 29) & 0x3;
        jint entityId = (jint)(jvm::lushr(pickKey, 32)) & 2147483647;
        jint y = ((jint)pickKey >> 7) & 0x7F;
        if (pickKey != lastKey) {
            lastKey = pickKey;
            jint j = 0;
            if (entityType == 2 && SceneGraph::isLocValid(Player::plane, x, y, pickKey)) {
                jvm::Ref<LocType> locType = LocTypeList::get(entityId);
                if (locType->multiLocs != nullptr) {
                    locType = locType->getMultiLoc();
                }
                if (locType == nullptr) {
                    continue;
                }
                if (MiniMenu::itemTargetMode == 1) {
                    MiniMenu::add(MiniMap::useCursor, pickKey, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::selectedObjText, MiniMenu::ARROW_CYAN, locType->name}), x, (jshort)14, LocalizedText::USE, y);
                } else if (MiniMenu::isTargeting) {
                    jvm::Ref<ParamType> paramType = MiniMenu::targetParamId == -1 ? jvm::Ref<ParamType>() : ParamTypeList::get(MiniMenu::targetParamId);
                    if ((MiniMenu::targetMask & 0x4) != 0 && ((paramType == nullptr) || (locType->getParam(paramType->defaultInt, MiniMenu::targetParamId) != paramType->defaultInt))) {
                        MiniMenu::add(MiniMenu::targetCursorId, pickKey, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::targetOpBase, MiniMenu::ARROW_CYAN, locType->name}), x, (jshort)38, MiniMenu::targetVerb, y);
                    }
                } else {
                    jvm::JArray<jvm::Ref<JagString> > locOps = locType->ops;
                    if (MiniMenu::DEBUG_OPS) {
                        locOps = MiniMenu::annotateOps(locOps);
                    }
                    if (locOps != nullptr) {
                        for (j = 4; j >= 0; j--) {
                            if (locOps[j] != nullptr) {
                                jshort actionId = (jshort)0;
                                if (j == 0) {
                                    actionId = (jshort)42;
                                }
                                if (j == 1) {
                                    actionId = (jshort)50;
                                }
                                jint cursorId = -1;
                                if (j == 2) {
                                    actionId = (jshort)49;
                                }
                                if (locType->cursor1Op == j) {
                                    cursorId = locType->cursor1;
                                }
                                if (j == 3) {
                                    actionId = (jshort)46;
                                }
                                if (j == locType->cursor2Op) {
                                    cursorId = locType->cursor2;
                                }
                                if (j == 4) {
                                    actionId = (jshort)1001;
                                }
                                MiniMenu::add(cursorId, pickKey, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::COLOR_CYAN, locType->name}), x, actionId, locOps[j], y);
                            }
                        }
                    }
                    MiniMenu::add(MiniMap::examineCursor, (jlong)locType->id, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::COLOR_CYAN, locType->name}), x, (jshort)1004, LocalizedText::EXAMINE, y);
                }
            }
            jint otherFineX = 0;
            jint otherFineY = 0;
            jint minFineX = 0;
            jint k = 0;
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
                            MiniMenu::addNpcEntries(otherNpc->type, x, NpcList::ids[k], y);
                        }
                    }
                    for (k = 0; k < PlayerList::size; k++) {
                        otherPlayer = PlayerList::players[PlayerList::ids[k]];
                        otherFineX = otherPlayer->xFine + 64 - otherPlayer->getSize() * 64;
                        otherFineY = otherPlayer->yFine + 64 - otherPlayer->getSize() * 64;
                        if (otherPlayer != nullptr && otherFineX >= minFineX && otherPlayer->getSize() <= npc->type->size - ((otherFineX - minFineX) >> 7) && otherFineY >= j && otherPlayer->getSize() <= npc->type->size - ((otherFineY - j) >> 7)) {
                            MiniMenu::addPlayerEntries(PlayerList::ids[k], y, otherPlayer, x);
                        }
                    }
                }
                MiniMenu::addNpcEntries(npc->type, x, entityId, y);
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
                            MiniMenu::addNpcEntries(otherNpc->type, x, NpcList::ids[k], y);
                        }
                    }
                    for (k = 0; k < PlayerList::size; k++) {
                        otherPlayer = PlayerList::players[PlayerList::ids[k]];
                        otherFineX = otherPlayer->xFine - (otherPlayer->getSize() - 1) * 64;
                        otherFineY = otherPlayer->yFine + 64 - otherPlayer->getSize() * 64;
                        if (otherPlayer != nullptr && otherPlayer != player && minFineX <= otherFineX && [&]() -> jboolean { jint seq1 = otherPlayer->getSize(); return seq1 <= player->getSize() - ((otherFineX - minFineX) >> 7); }() && otherFineY >= j && [&]() -> jboolean { jint seq2 = otherPlayer->getSize(); return seq2 <= player->getSize() - ((otherFineY - j) >> 7); }()) {
                            MiniMenu::addPlayerEntries(PlayerList::ids[k], y, otherPlayer, x);
                        }
                    }
                }
                MiniMenu::addPlayerEntries(entityId, y, player, x);
            }
            if (entityType == 3) {
                jvm::Ref<LinkedList> objStacks = SceneGraph::objStacks[Player::plane][x][y];
                if (objStacks != nullptr) {
                    for (jvm::Ref<ObjStackNode> node = jvm::jcast<ObjStackNode>(objStacks->tail()); node != nullptr; node = jvm::jcast<ObjStackNode>(objStacks->prev())) {
                        j = node->value->type;
                        jvm::Ref<ObjType> objType = ObjTypeList::get(j);
                        if (MiniMenu::itemTargetMode == 1) {
                            MiniMenu::add(MiniMap::useCursor, (jlong)j, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::selectedObjText, MiniMenu::ARROW_ORANGE, objType->name}), x, (jshort)33, LocalizedText::USE, y);
                        } else if (MiniMenu::isTargeting) {
                            jvm::Ref<ParamType> paramType = MiniMenu::targetParamId == -1 ? jvm::Ref<ParamType>() : ParamTypeList::get(MiniMenu::targetParamId);
                            if ((MiniMenu::targetMask & 0x1) != 0 && ((paramType == nullptr) || (objType->getParam(paramType->defaultInt, MiniMenu::targetParamId) != paramType->defaultInt))) {
                                MiniMenu::add(MiniMenu::targetCursorId, (jlong)j, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::targetOpBase, MiniMenu::ARROW_ORANGE, objType->name}), x, (jshort)39, MiniMenu::targetVerb, y);
                            }
                        } else {
                            jvm::JArray<jvm::Ref<JagString> > objOps = objType->ops;
                            if (MiniMenu::DEBUG_OPS) {
                                objOps = MiniMenu::annotateOps(objOps);
                            }
                            for (otherFineX = 4; otherFineX >= 0; otherFineX--) {
                                if (objOps != nullptr && objOps[otherFineX] != nullptr) {
                                    jbyte actionCode = (jbyte)0;
                                    if (otherFineX == 0) {
                                        actionCode = (jbyte)21;
                                    }
                                    if (otherFineX == 1) {
                                        actionCode = (jbyte)34;
                                    }
                                    jint cursorId = -1;
                                    if (otherFineX == objType->cursor1Op) {
                                        cursorId = objType->cursor1;
                                    }
                                    if (otherFineX == 2) {
                                        actionCode = (jbyte)18;
                                    }
                                    if (objType->cursor2Op == otherFineX) {
                                        cursorId = objType->cursor2;
                                    }
                                    if (otherFineX == 3) {
                                        actionCode = (jbyte)20;
                                    }
                                    if (otherFineX == 4) {
                                        actionCode = (jbyte)24;
                                    }
                                    MiniMenu::add(cursorId, (jlong)j, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::COLOR_ITEM_ORANGE, objType->name}), x, (jshort)actionCode, objOps[otherFineX], y);
                                }
                            }
                            MiniMenu::add(MiniMap::examineCursor, (jlong)j, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::COLOR_ITEM_ORANGE, objType->name}), x, (jshort)1002, LocalizedText::EXAMINE, y);
                        }
                    }
                }
            }
        }
    }
}

// client!bc.f (B)Lclient!na;
jvm::Ref<JagString> MiniMenu::getTooltipText() {
    jvm::Ref<JagString> tooltipText;
    if (MiniMenu::itemTargetMode == 1 && MiniMenu::size < 2) {
        tooltipText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::USE, LocalizedText::MINISEPARATOR, MiniMenu::selectedObjText, MiniMenu::ARROW_SUFFIX});
    } else if (MiniMenu::isTargeting && MiniMenu::size < 2) {
        tooltipText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::targetVerb, LocalizedText::MINISEPARATOR, MiniMenu::targetOpBase, MiniMenu::ARROW_SUFFIX});
    } else if (Cheat::shiftClick && Keyboard::pressedKeys[Keyboard::KEY_SHIFT] && MiniMenu::size > 2) {
        tooltipText = MiniMenu::getOp(MiniMenu::size - 2);
    } else {
        tooltipText = MiniMenu::getOp(MiniMenu::size - 1);
    }
    if (MiniMenu::size > 2) {
        tooltipText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{tooltipText, MiniMenu::MORE_OPTIONS_PREFIX, JagString::parseInt(MiniMenu::size - 2), LocalizedText::MOREOPTIONS});
    }
    return tooltipText;
}

// client!wk.a (I[Lclient!na;)[Lclient!na;
jvm::JArray<jvm::Ref<JagString> > MiniMenu::annotateOps(jvm::JArray<jvm::Ref<JagString> > ops) {
    jvm::JArray<jvm::Ref<JagString> > annotatedOps = jvm::JArray<jvm::Ref<JagString> >(5);
    for (jint i = 0; i < 5; i++) {
        annotatedOps[i] = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{JagString::parseInt(i), MiniMenu::COLON_SEPARATOR});
        if (ops != nullptr && ops[i] != nullptr) {
            annotatedOps[i] = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{annotatedOps[i], ops[i]});
        }
    }
    return annotatedOps;
}

// client!u.a (Lclient!me;IIII)V
void MiniMenu::addNpcEntries(jvm::Ref<NpcType> npcType, jint npcIndex, jint key, jint intArg2) {
    if (MiniMenu::size >= 400) {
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
        npcName = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{npcName, MiniMenu::getCombatLevelColor(npcType->combatLevel, PlayerList::self->combatLevel), MiniMenu::OPEN_PARENTHESIS, levelLabel, JagString::parseInt(npcType->combatLevel), MiniMenu::CLOSE_PARENTHESIS});
    }
    if (MiniMenu::itemTargetMode == 1) {
        MiniMenu::add(MiniMap::useCursor, (jlong)key, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::selectedObjText, MiniMenu::ARROW_YELLOW, npcName}), npcIndex, (jshort)26, LocalizedText::USE, intArg2);
    } else if (MiniMenu::isTargeting) {
        jvm::Ref<ParamType> paramType = MiniMenu::targetParamId == -1 ? jvm::Ref<ParamType>() : ParamTypeList::get(MiniMenu::targetParamId);
        if ((MiniMenu::targetMask & 0x2) != 0 && ((paramType == nullptr) || (npcType->getParam(MiniMenu::targetParamId, paramType->defaultInt) != paramType->defaultInt))) {
            MiniMenu::add(MiniMenu::targetCursorId, (jlong)key, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::targetOpBase, MiniMenu::ARROW_YELLOW, npcName}), npcIndex, (jshort)45, MiniMenu::targetVerb, intArg2);
        }
    } else {
        jvm::JArray<jvm::Ref<JagString> > npcOps = npcType->ops;
        if (MiniMenu::DEBUG_OPS) {
            npcOps = MiniMenu::annotateOps(npcOps);
        }
        jint opIndex = 0;
        if (npcOps != nullptr) {
            for (opIndex = 4; opIndex >= 0; opIndex--) {
                if (npcOps[opIndex] != nullptr && ((client::game != 0) || !npcOps[opIndex]->equalsIgnoreCase(LocalizedText::ATTACK))) {
                    jbyte actionCode = (jbyte)0;
                    if (opIndex == 0) {
                        actionCode = (jbyte)17;
                    }
                    if (opIndex == 1) {
                        actionCode = (jbyte)16;
                    }
                    jint cursorId = -1;
                    if (opIndex == 2) {
                        actionCode = (jbyte)4;
                    }
                    if (opIndex == 3) {
                        actionCode = (jbyte)19;
                    }
                    if (npcType->cursor1Op == opIndex) {
                        cursorId = npcType->cursor1;
                    }
                    if (opIndex == npcType->cursor2Op) {
                        cursorId = npcType->cursor2;
                    }
                    if (opIndex == 4) {
                        actionCode = (jbyte)2;
                    }
                    MiniMenu::add(cursorId, (jlong)key, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::COLOR_YELLOW, npcName}), npcIndex, (jshort)actionCode, npcOps[opIndex], intArg2);
                }
            }
        }
        if (client::game == 0 && npcOps != nullptr) {
            for (opIndex = 4; opIndex >= 0; opIndex--) {
                if (npcOps[opIndex] != nullptr && npcOps[opIndex]->equalsIgnoreCase(LocalizedText::ATTACK)) {
                    jshort priority = (jshort)0;
                    if (npcType->combatLevel > PlayerList::self->combatLevel) {
                        priority = (jshort)2000;
                    }
                    jshort attackActionCode = (jshort)0;
                    if (opIndex == 0) {
                        attackActionCode = (jshort)17;
                    }
                    if (opIndex == 1) {
                        attackActionCode = (jshort)16;
                    }
                    if (opIndex == 2) {
                        attackActionCode = (jshort)4;
                    }
                    if (opIndex == 3) {
                        attackActionCode = (jshort)19;
                    }
                    if (opIndex == 4) {
                        attackActionCode = (jshort)2;
                    }
                    if (attackActionCode != 0) {
                        attackActionCode += priority;
                    }
                    MiniMenu::add(npcType->attackCursor, (jlong)key, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::COLOR_YELLOW, npcName}), npcIndex, attackActionCode, npcOps[opIndex], intArg2);
                }
            }
        }
        MiniMenu::add(MiniMap::examineCursor, (jlong)key, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::COLOR_YELLOW, npcName}), npcIndex, (jshort)1007, LocalizedText::EXAMINE, intArg2);
    }
}

// client!rj.a (IIILclient!e;I)V
void MiniMenu::addPlayerEntries(jint playerIndex, jint key, jvm::Ref<Player> other, jint intArg2) {
    if ((PlayerList::self == other) || (MiniMenu::size >= 400)) {
        return;
    }
    jvm::Ref<JagString> string;
    if (other->skill == 0) {
        jboolean withinCombatRange = true;
        if (PlayerList::self->combatRange != -1 && other->combatRange != -1) {
            jint highestCombatLevel = std::max<jint>(other->combatLevel, PlayerList::self->combatLevel);
            jint highestCombatRange = std::min<jint>(other->combatRange, PlayerList::self->combatRange);
            jint calc = (highestCombatLevel * 10) / 100 + highestCombatRange + 5;
            jint combatDelta = PlayerList::self->combatLevel - other->combatLevel;
            if (combatDelta < 0) {
                combatDelta = -combatDelta;
            }
            if (calc < combatDelta) {
                withinCombatRange = false;
            }
        }
        jvm::Ref<JagString> levelLabel = client::game == 1 ? LocalizedText::RATING : LocalizedText::LEVEL;
        if (other->combatLevelWithSummoning > other->combatLevel) {
            string = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{other->getName(), withinCombatRange ? MiniMenu::getCombatLevelColor(other->combatLevel, PlayerList::self->combatLevel) : MiniMenu::COLOR_WHITE, MiniMenu::OPEN_PARENTHESIS, levelLabel, JagString::parseInt(other->combatLevel), MiniMenu::PLUS, JagString::parseInt(other->combatLevelWithSummoning - other->combatLevel), MiniMenu::CLOSE_PARENTHESIS});
        } else {
            string = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{other->getName(), withinCombatRange ? MiniMenu::getCombatLevelColor(other->combatLevel, PlayerList::self->combatLevel) : MiniMenu::COLOR_WHITE, MiniMenu::OPEN_PARENTHESIS, levelLabel, JagString::parseInt(other->combatLevel), MiniMenu::CLOSE_PARENTHESIS});
        }
    } else {
        string = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{other->getName(), MiniMenu::OPEN_PARENTHESIS, LocalizedText::SKILL, JagString::parseInt(other->skill), MiniMenu::CLOSE_PARENTHESIS});
    }
    jint i = 0;
    if (MiniMenu::itemTargetMode == 1) {
        MiniMenu::add(MiniMap::useCursor, (jlong)playerIndex, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::selectedObjText, MiniMenu::ARROW_WHITE, string}), intArg2, (jshort)1, LocalizedText::USE, key);
    } else if (!MiniMenu::isTargeting) {
        for (i = 7; i >= 0; i--) {
            if (Player::options[i] != nullptr) {
                jshort priority = (jshort)0;
                if (client::game == 0 && Player::options[i]->equalsIgnoreCase(LocalizedText::ATTACK)) {
                    if (other->combatLevel > PlayerList::self->combatLevel) {
                        priority = (jshort)2000;
                    }
                    if (PlayerList::self->team != 0 && other->team != 0) {
                        if (PlayerList::self->team == other->team) {
                            priority = (jshort)2000;
                        } else {
                            priority = (jshort)0;
                        }
                    }
                } else if (Player::secondaryOptions[i]) {
                    priority = (jshort)2000;
                }
                jshort baseActionCode = MiniMenu::PLAYER_OPTION_ACTION_CODES[i];
                jshort actionCode = (jshort)(baseActionCode + priority);
                MiniMenu::add(Player::cursors[i], (jlong)playerIndex, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::COLOR_WHITE, string}), intArg2, actionCode, Player::options[i], key);
            }
        }
    } else if ((MiniMenu::targetMask & 0x8) != 0) {
        MiniMenu::add(MiniMenu::targetCursorId, (jlong)playerIndex, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::targetOpBase, MiniMenu::ARROW_WHITE, string}), intArg2, (jshort)15, MiniMenu::targetVerb, key);
    }
    for (i = 0; i < MiniMenu::size; i++) {
        if (MiniMenu::actions[i] == 60) {
            MiniMenu::opBases[i] = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::COLOR_WHITE, string});
            break;
        }
    }
}

// client!aj.a (BILclient!be;)I
jint MiniMenu::getOpCursor(jint opIndex, jvm::Ref<Component> component) {
    if (!InterfaceList::getServerActiveProperties(component)->isButtonEnabled(opIndex) && component->onOptionClick == nullptr) {
        return -1;
    } else if ((component->dragTargets == nullptr) || (opIndex >= component->dragTargets.length())) {
        return -1;
    } else {
        return component->dragTargets[opIndex];
    }
}

// client!il.a (III)V
void MiniMenu::setWalkDestination(jint plane, jint tileX, jint tileY) {
    MiniMenu::walkPending = true;
    MiniMenu::walkDestPlane = plane;
    MiniMenu::walkDestTileX = tileX;
    MiniMenu::walkDestTileY = tileY;
    MiniMenu::clickTileX = -1;
    MiniMenu::clickTileY = -1;
}

// client!wi.c (II)Z
jboolean MiniMenu::isComponentOptionAction(jint index) {
    if (index < 0) {
        return false;
    }
    jint action = (jint)MiniMenu::actions[index];
    if (action >= 2000) {
        action -= 2000;
    }
    return action == 1003;
}

// client!ud.a (ILclient!be;)Z
jboolean MiniMenu::handleSpecialButtonAction(jvm::Ref<Component> component) {
    if (component->clientCode == 205) {
        Protocol::logoutOnDisconnectTimer = 250;
        return true;
    } else {
        return false;
    }
}

// client!ec.a (B)V
void MiniMenu::cancelTargeting() {
    if (!MiniMenu::isTargeting) {
        return;
    }
    jvm::Ref<Component> component = InterfaceList::getComponent(MiniMenu::targetInterfaceId, MiniMenu::targetChildId);
    if (component != nullptr && component->onUseWith != nullptr) {
        jvm::Ref<HookRequest> hookRequest = jvm::jnew<HookRequest>();
        hookRequest->arguments = component->onUseWith;
        hookRequest->source = component;
        ScriptRunner::run(hookRequest);
    }
    MiniMenu::isTargeting = false;
    MiniMenu::defaultCursorId = -1;
    InterfaceList::redraw(component);
}

// client!ub.b (IIIIIII)V
void MiniMenu::startTargeting(jint interfaceId, jint childId, jint mask, jint paramId, jint cursorId, jint defaultCursor) {
    jvm::Ref<Component> component = InterfaceList::getComponent(interfaceId, childId);
    if (component != nullptr && component->onUse != nullptr) {
        jvm::Ref<HookRequest> hookRequest = jvm::jnew<HookRequest>();
        hookRequest->source = component;
        hookRequest->arguments = component->onUse;
        ScriptRunner::run(hookRequest);
    }
    MiniMenu::targetChildId = childId;
    MiniMenu::targetParamId = paramId;
    MiniMenu::targetInterfaceId = interfaceId;
    MiniMenu::targetMask = mask;
    MiniMenu::isTargeting = true;
    MiniMenu::targetCursorId = cursorId;
    MiniMenu::defaultCursorId = defaultCursor;
    InterfaceList::redraw(component);
}

// client!dm.a (Lclient!be;III)V
void MiniMenu::renderTooltip(jvm::Ref<Component> component, jint y, jint x) {
    if (MiniMenu::size < 2 && MiniMenu::itemTargetMode == 0 && !MiniMenu::isTargeting) {
        return;
    }
    jvm::Ref<JagString> tooltipText = MiniMenu::getTooltipText();
    if (component == nullptr) {
        jint wavyWidth = Fonts::b12Full->renderWavyText(tooltipText, x + 4, y - -15, client::aRandom1, MiniMenu::gregorianDateSeed);
        InterfaceList::redrawScreen(x + 4, Fonts::b12Full->getStringWidth(tooltipText) + wavyWidth, y, 15);
        return;
    }
    jvm::Ref<Font> font = component->getFont(Sprites::nameIcons);
    if (font == nullptr) {
        font = Fonts::b12Full;
    }
    font->renderWavyTextAligned(tooltipText, x, y, component->width, component->height, component->color, component->shadowColor, component->halign, component->valign, client::aRandom1, MiniMenu::gregorianDateSeed, MiniMenu::tooltipBounds);
    InterfaceList::redrawScreen(MiniMenu::tooltipBounds[0], MiniMenu::tooltipBounds[2], MiniMenu::tooltipBounds[1], MiniMenu::tooltipBounds[3]);
}

// client!ej.h (I)V
void MiniMenu::processClick() {
    if (MiniMenu::clickProcessingState == 2) {
        if (ScriptRunner::interfaceMouseX == Mouse::lastHandledClickX && ScriptRunner::interfaceMouseY == Mouse::lastHandledClickY) {
            MiniMenu::clickProcessingState = 0;
            if (Cheat::shiftClick && Keyboard::pressedKeys[Keyboard::KEY_SHIFT] && MiniMenu::size > 2) {
                MiniMenu::doAction(MiniMenu::size - 2);
            } else {
                MiniMenu::doAction(MiniMenu::size - 1);
            }
        }
    } else if (ScriptRunner::interfaceMouseX == Mouse::clickX && ScriptRunner::interfaceMouseY == Mouse::clickY) {
        MiniMenu::clickProcessingState = 0;
        if (Cheat::shiftClick && Keyboard::pressedKeys[Keyboard::KEY_SHIFT] && MiniMenu::size > 2) {
            MiniMenu::doAction(MiniMenu::size - 2);
        } else {
            MiniMenu::doAction(MiniMenu::size - 1);
        }
    } else {
        Mouse::lastHandledClickY = Mouse::clickY;
        MiniMenu::clickProcessingState = 2;
        Mouse::lastHandledClickX = Mouse::clickX;
    }
}

// client!aa.a (IZI)V
void MiniMenu::sendComponentClickPacket(jint slot, jint componentId) {
    Protocol::outboundBuffer->p1isaac(132);
    Protocol::outboundBuffer->imp4(componentId);
    Protocol::outboundBuffer->ip2(slot);
}

// client!lf.b (I)V
void MiniMenu::drawA() {
    jint menuY = InterfaceList::menuY;
    jint menuWidth = InterfaceList::menuWidth;
    jint menuX = InterfaceList::menuX;
    jint menuHeight = InterfaceList::menuHeight;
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
    jint mouseY = Mouse::lastMouseY;
    jint mouseX = Mouse::lastMouseX;
    for (jint i = 0; i < MiniMenu::size; i++) {
        jint entryY = (MiniMenu::size - i - 1) * 15 + menuY + 31;
        jint color = 16777215;
        if (menuX < mouseX && mouseX < menuX + menuWidth && entryY - 13 < mouseY && mouseY < entryY + 3) {
            color = 16776960;
        }
        Fonts::b12Full->renderLeft(MiniMenu::getOp(i), menuX + 3, entryY, color, 0);
    }
    InterfaceList::forceRedrawScreen(InterfaceList::menuX, InterfaceList::menuY, InterfaceList::menuHeight, InterfaceList::menuWidth);
}

// client!ij.a (B)V
void MiniMenu::drawB() {
    jint menuX = InterfaceList::menuX;
    jint menuY = InterfaceList::menuY;
    jint menuHeight = InterfaceList::menuHeight;
    jint menuWidth = InterfaceList::menuWidth;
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
    jint mouseX = 0;
    jint mouseY = 0;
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
    jint i = 0;
    jint entryY = 0;
    for (i = 0; i < MiniMenu::size; i++) {
        entryY = (MiniMenu::size - i - 1) * 15 + menuY + 35;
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
    jint textColor = 0;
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
    for (i = 0; i < MiniMenu::size; i++) {
        entryY = (MiniMenu::size - i - 1) * 15 + menuY + 35;
        textColor = LoginManager::menuTextColor;
        if (menuX < mouseX && menuWidth + menuX > mouseX && entryY - 13 < mouseY && mouseY < entryY + 3) {
            textColor = LoginManager::menuHighlightTextColor;
        }
        Fonts::b12Full->renderLeft(MiniMenu::getOp(i), menuX + 3, entryY, textColor, 0);
    }
    InterfaceList::forceRedrawScreen(InterfaceList::menuX, InterfaceList::menuY, InterfaceList::menuHeight, InterfaceList::menuWidth);
}

// static initializers, in Java's textual order
void MiniMenu::clinit() {
    COLOR_GREEN = JagString::parse(jvm::String("<col=00ff00>"));
    ARROW_ORANGE = JagString::parse(jvm::String(" )2> <col=ff9040>"));
    ops = jvm::JArray<jvm::Ref<JagString> >(500);
    opBases = jvm::JArray<jvm::Ref<JagString> >(500);
    actions = jvm::JArray<jshort>(500);
    cursors = jvm::JArray<jint>(500);
    keys = jvm::JArray<jlong>(500);
    intArgs1 = jvm::JArray<jint>(500);
    intArgs2 = jvm::JArray<jint>(500);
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
    tooltipBounds = jvm::JArray<jint>(4);
    PLAYER_OPTION_ACTION_CODES = jvm::JArray<jshort>{(jshort)30, (jshort)6, (jshort)31, (jshort)29, (jshort)10, (jshort)44, (jshort)37, (jshort)57};
}


} // namespace rt4
