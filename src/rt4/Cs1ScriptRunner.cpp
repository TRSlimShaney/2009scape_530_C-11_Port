#include "rt4/Cs1ScriptRunner.h"

#include <cmath>

#include "rt4/Buffer.h"
#include "rt4/Camera.h"
#include "rt4/Cheat.h"
#include "rt4/Component.h"
#include "rt4/ComponentPointer.h"
#include "rt4/Flames.h"
#include "rt4/FogManager.h"
#include "rt4/Font.h"
#include "rt4/Fonts.h"
#include "rt4/FrameBuffer.h"
#include "rt4/GameShell.h"
#include "rt4/GlCleaner.h"
#include "rt4/GlRaster.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlSprite.h"
#include "rt4/HashTable.h"
#include "rt4/HookRequest.h"
#include "rt4/IndexedSprite.h"
#include "rt4/IntUtils.h"
#include "rt4/InterfaceList.h"
#include "rt4/Inv.h"
#include "rt4/JagString.h"
#include "rt4/Js5CachedResourceProvider.h"
#include "rt4/LinkedList.h"
#include "rt4/LocalizedText.h"
#include "rt4/LoginManager.h"
#include "rt4/MapElement.h"
#include "rt4/MathUtils.h"
#include "rt4/MiniMap.h"
#include "rt4/MiniMenu.h"
#include "rt4/Model.h"
#include "rt4/Mouse.h"
#include "rt4/Node.h"
#include "rt4/ObjType.h"
#include "rt4/ObjTypeList.h"
#include "rt4/PadFocus.h"
#include "rt4/Packet.h"
#include "rt4/PathingEntity.h"
#include "rt4/Player.h"
#include "rt4/PlayerAppearance.h"
#include "rt4/PlayerList.h"
#include "rt4/PlayerSkillXpTable.h"
#include "rt4/Preferences.h"
#include "rt4/PrivilegedRequest.h"
#include "rt4/Protocol.h"
#include "rt4/Rasteriser.h"
#include "rt4/ScriptRunner.h"
#include "rt4/SeqType.h"
#include "rt4/SeqTypeList.h"
#include "rt4/ServerActiveProperties.h"
#include "rt4/SoftwareModel.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/SoftwareSprite.h"
#include "rt4/Sprite.h"
#include "rt4/Sprites.h"
#include "rt4/StringUtils.h"
#include "rt4/VarpDomain.h"
#include "rt4/WorldMap.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<JagString> Cs1ScriptRunner::CS1_PLACEHOLDER_1;
jvm::Ref<JagString> Cs1ScriptRunner::CS1_PLACEHOLDER_2;
jvm::Ref<JagString> Cs1ScriptRunner::CS1_PLACEHOLDER_3;
jvm::Ref<JagString> Cs1ScriptRunner::CS1_PLACEHOLDER_4;
jvm::Ref<JagString> Cs1ScriptRunner::CS1_PLACEHOLDER_5;
jvm::Ref<JagString> Cs1ScriptRunner::CS1_PLACEHOLDER_DNS;
jvm::Ref<JagString> Cs1ScriptRunner::CACHE_STAT_SEPARATOR;
jvm::Ref<JagString> Cs1ScriptRunner::CACHE_STAT_SUFFIX;
constexpr int Cs1ScriptRunner::SCROLLBAR_TRACK_COLOR;
constexpr int Cs1ScriptRunner::SCROLLBAR_THUMB_COLOR;
constexpr int Cs1ScriptRunner::SCROLLBAR_THUMB_HIGHLIGHT_COLOR;
constexpr int Cs1ScriptRunner::SCROLLBAR_THUMB_SHADOW_COLOR;
constexpr int Cs1ScriptRunner::TOOLTIP_DISPLAY_DELAY;
jvm::JArray<jvm::Ref<Component> > Cs1ScriptRunner::deferredDragComponents;
int Cs1ScriptRunner::deferredDragRenderY;
int Cs1ScriptRunner::deferredDragRenderX;
jvm::Ref<Component> Cs1ScriptRunner::dragParentComponent;
jvm::Ref<Component> Cs1ScriptRunner::draggedComponent;
bool Cs1ScriptRunner::isDragging = false;
int Cs1ScriptRunner::dragBoundsMinX = -1;
int Cs1ScriptRunner::dragStartMouseY = 0;
int Cs1ScriptRunner::tooltipRenderX = -1;
jvm::Ref<Component> Cs1ScriptRunner::pleaseWaitComponent;
int Cs1ScriptRunner::gameSceneTooltipX = -1;
int Cs1ScriptRunner::tooltipRenderY = -1;
int Cs1ScriptRunner::cachedActiveSpriteId = -1;
int Cs1ScriptRunner::cachedDefaultSpriteId = -1;
int Cs1ScriptRunner::worldMapViewportX;
int Cs1ScriptRunner::worldMapViewportY;
int Cs1ScriptRunner::mapHighlightPulseCounter;
int Cs1ScriptRunner::dragStartMouseX = 0;
int Cs1ScriptRunner::dragElapsedTicks;
bool Cs1ScriptRunner::isMenuOpen = false;

Cs1ScriptRunner::Cs1ScriptRunner() {
}

Cs1ScriptRunner::~Cs1ScriptRunner() {
}

int Cs1ScriptRunner::run(int scriptIndex, jvm::Ref<Component> component) {
    if ((component->cs1Scripts == nullptr) || (scriptIndex >= component->cs1Scripts.length())) {
        return -2;
    }
    try {
        jvm::JArray<int> script = component->cs1Scripts[scriptIndex];
        int8_t accumulatorMode = (int8_t)0;
        int accumulator = 0;
        int pc = 0;
        while (true) {
            int value = 0;
            int opcode = script[pc++];
            int8_t nextAccumulatorMode = (int8_t)0;
            if (opcode == 0) {
                return accumulator;
            }
            if (opcode == 15) {
                nextAccumulatorMode = (int8_t)1;
            }
            if (opcode == 16) {
                nextAccumulatorMode = (int8_t)2;
            }
            if (opcode == 1) {
                value = PlayerSkillXpTable::boostedLevels[script[pc++]];
            }
            if (opcode == 17) {
                nextAccumulatorMode = (int8_t)3;
            }
            if (opcode == 2) {
                value = PlayerSkillXpTable::baseLevels[script[pc++]];
            }
            if (opcode == 3) {
                value = PlayerSkillXpTable::experience[script[pc++]];
            }
            int pc2 = 0;
            jvm::Ref<Component> otherComponent;
            int pc3 = 0;
            int i = 0;
            if (opcode == 4) {
                pc2 = script[pc++] << 16;
                int componentId = pc2 + script[pc++];
                otherComponent = InterfaceList::getComponent(componentId);
                pc3 = script[pc++];
                if (pc3 != -1 && (!ObjTypeList::get(pc3)->members || LoginManager::mapMembers)) {
                    for (i = 0; i < otherComponent->objTypes.length(); i++) {
                        if (pc3 + 1 == otherComponent->objTypes[i]) {
                            value += otherComponent->objCounts[i];
                        }
                    }
                }
            }
            if (opcode == 5) {
                value = VarpDomain::activeVarps[script[pc++]];
            }
            if (opcode == 6) {
                value = PlayerSkillXpTable::xpLevelLookup[PlayerSkillXpTable::baseLevels[script[pc++]] - 1];
            }
            if (opcode == 7) {
                value = VarpDomain::activeVarps[script[pc++]] * 100 / 46875;
            }
            if (opcode == 8) {
                value = PlayerList::self->combatLevel;
            }
            if (opcode == 9) {
                for (pc2 = 0; pc2 < 25; pc2++) {
                    if (PlayerSkillXpTable::ENABLED_SKILLS[pc2]) {
                        value += PlayerSkillXpTable::baseLevels[pc2];
                    }
                }
            }
            if (opcode == 10) {
                pc2 = script[pc++] << 16;
                pc2 += script[pc++];
                otherComponent = InterfaceList::getComponent(pc2);
                pc3 = script[pc++];
                if (pc3 != -1 && (!ObjTypeList::get(pc3)->members || LoginManager::mapMembers)) {
                    for (i = 0; i < otherComponent->objTypes.length(); i++) {
                        if (otherComponent->objTypes[i] == pc3 + 1) {
                            value = 999999999;
                            break;
                        }
                    }
                }
            }
            if (opcode == 11) {
                value = Player::runEnergy;
            }
            if (opcode == 12) {
                value = Player::weight;
            }
            if (opcode == 13) {
                pc2 = VarpDomain::activeVarps[script[pc++]];
                int bitIndex = script[pc++];
                value = ((jvm::ishl(0x1, bitIndex)) & pc2) == 0 ? 0 : 1;
            }
            if (opcode == 14) {
                pc2 = script[pc++];
                value = VarpDomain::getVarbit(pc2);
            }
            if (opcode == 18) {
                value = (PlayerList::self->xFine >> 7) + Camera::originX;
            }
            if (opcode == 19) {
                value = (PlayerList::self->yFine >> 7) + Camera::originY;
            }
            if (opcode == 20) {
                value = script[pc++];
            }
            if (nextAccumulatorMode == 0) {
                if (accumulatorMode == 0) {
                    accumulator += value;
                }
                if (accumulatorMode == 1) {
                    accumulator -= value;
                }
                if (accumulatorMode == 2 && value != 0) {
                    accumulator = jvm::idiv(accumulator, value);
                }
                if (accumulatorMode == 3) {
                    accumulator *= value;
                }
                accumulatorMode = (int8_t)0;
            } else {
                accumulatorMode = nextAccumulatorMode;
            }
        }
    } catch (const jvm::Exception&) {
        return -1;
    }
}

jvm::Ref<JagString> Cs1ScriptRunner::interpolate(jvm::Ref<Component> component, jvm::Ref<JagString> text) {
    if (text->indexOf(JagString::PERCENT_SIGN) == -1) {
        return text;
    }
    while (true) {
        int index = text->indexOf(CS1_PLACEHOLDER_1);
        if (index == -1) {
            while (true) {
                index = text->indexOf(CS1_PLACEHOLDER_2);
                if (index == -1) {
                    while (true) {
                        index = text->indexOf(CS1_PLACEHOLDER_3);
                        if (index == -1) {
                            while (true) {
                                index = text->indexOf(CS1_PLACEHOLDER_4);
                                if (index == -1) {
                                    while (true) {
                                        index = text->indexOf(CS1_PLACEHOLDER_5);
                                        if (index == -1) {
                                            while (true) {
                                                index = text->indexOf(CS1_PLACEHOLDER_DNS);
                                                if (index == -1) {
                                                    return text;
                                                }
                                                jvm::Ref<JagString> dnsString = JagString::EMPTY;
                                                if (Player::lastLogAddress != nullptr) {
                                                    dnsString = JagString::formatIp(Player::lastLogAddress->intArg2);
                                                    if (Player::lastLogAddress->result != nullptr) {
                                                        jvm::JArray<int8_t> dnsBytes = jvm::getBytesLatin1((jvm::jcast<jvm::JStringBox>(Player::lastLogAddress->result)->value));
                                                        dnsString = JagString::decodeString(dnsBytes, dnsBytes.length(), 0);
                                                    }
                                                }
                                                text = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{text->substring(index, 0), dnsString, text->substring(index + 4)});
                                            }
                                        }
                                        text = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{text->substring(index, 0), StringUtils::toString(run(4, component)), text->substring(index + 2)});
                                    }
                                }
                                text = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{text->substring(index, 0), StringUtils::toString(run(3, component)), text->substring(index + 2)});
                            }
                        }
                        text = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{text->substring(index, 0), StringUtils::toString(run(2, component)), text->substring(index + 2)});
                    }
                }
                text = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{text->substring(index, 0), StringUtils::toString(run(1, component)), text->substring(index + 2)});
            }
        }
        text = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{text->substring(index, 0), StringUtils::toString(run(0, component)), text->substring(index + 2)});
    }
}

bool Cs1ScriptRunner::isTrue(jvm::Ref<Component> component) {
    if (component->cs1ComparisonOpcodes == nullptr) {
        return false;
    }
    for (int i = 0; i < component->cs1ComparisonOpcodes.length(); i++) {
        int value = run(i, component);
        int operand = component->cs1ComparisonOperands[i];
        if (component->cs1ComparisonOpcodes[i] == 2) {
            if (operand <= value) {
                return false;
            }
        } else if (component->cs1ComparisonOpcodes[i] == 3) {
            if (value <= operand) {
                return false;
            }
        } else if (component->cs1ComparisonOpcodes[i] == 4) {
            if (value == operand) {
                return false;
            }
        } else if (operand != value) {
            return false;
        }
    }
    return true;
}

void Cs1ScriptRunner::renderComponent(int clipLeft, int parentY, int parentX, jvm::JArray<jvm::Ref<Component> > components, int clipRight, int layer, int clipTop, int clipBottom, int parentRectangle) {
    if (GlRenderer::enabled) {
        GlRaster::setClip(clipLeft, clipTop, clipRight, clipBottom);
    } else {
        SoftwareRaster::setClip(clipLeft, clipTop, clipRight, clipBottom);
        Rasteriser::prepare();
    }
    for (int i = 0; i < components.length(); i++) {
        jvm::Ref<Component> component = components[i];
        if (component != nullptr && ((component->overlayer == layer) || (layer == -1412584499 && component == draggedComponent))) {
            int rectangle = 0;
            if (parentRectangle == -1) {
                InterfaceList::rectangleX[InterfaceList::rectangles] = parentX + component->x;
                InterfaceList::rectangleY[InterfaceList::rectangles] = component->y + parentY;
                InterfaceList::rectangleWidth[InterfaceList::rectangles] = component->width;
                InterfaceList::rectangleHeight[InterfaceList::rectangles] = component->height;
                rectangle = InterfaceList::rectangles++;
            } else {
                rectangle = parentRectangle;
            }
            component->rectangleLoop = client::loop;
            component->rectangle = rectangle;
            if (!component->if3 || !InterfaceList::isHidden(component)) {
                if (component->clientCode > 0) {
                    applyClientCode(component);
                }
                int componentY = parentY + component->y;
                int alpha = component->alpha;
                int componentX = component->x + parentX;
                if (Cheat::qaOpTest && ((InterfaceList::getServerActiveProperties(component)->events != 0) || (component->type == 0)) && alpha > 127) {
                    alpha = 127;
                }
                int drawLeft = 0;
                int drawTop = 0;
                if (component == draggedComponent) {
                    if (layer != -1412584499 && !component->dragRenderBehavior) {
                        deferredDragRenderX = parentX;
                        deferredDragRenderY = parentY;
                        deferredDragComponents = components;
                        continue;
                    }
                    if (isDragging && InterfaceList::dragParentFound) {
                        drawTop = Mouse::lastMouseY;
                        drawLeft = Mouse::lastMouseX;
                        drawTop -= dragStartMouseY;
                        if (drawTop < InterfaceList::dragParentY) {
                            drawTop = InterfaceList::dragParentY;
                        }
                        if (drawTop + component->height > dragParentComponent->height + InterfaceList::dragParentY) {
                            drawTop = dragParentComponent->height + InterfaceList::dragParentY - component->height;
                        }
                        componentY = drawTop;
                        drawLeft -= dragStartMouseX;
                        if (dragBoundsMinX > drawLeft) {
                            drawLeft = dragBoundsMinX;
                        }
                        if (dragParentComponent->width + dragBoundsMinX < component->width + drawLeft) {
                            drawLeft = dragParentComponent->width + dragBoundsMinX - component->width;
                        }
                        componentX = drawLeft;
                    }
                    if (!component->dragRenderBehavior) {
                        alpha = 128;
                    }
                }
                int drawRight = 0;
                int drawBottom = 0;
                int temp1 = 0;
                int temp2 = 0;
                if (component->type == 2) {
                    drawBottom = clipBottom;
                    drawRight = clipRight;
                    drawTop = clipTop;
                    drawLeft = clipLeft;
                } else {
                    drawTop = componentY > clipTop ? componentY : clipTop;
                    drawLeft = clipLeft < componentX ? componentX : clipLeft;
                    temp1 = component->width + componentX;
                    temp2 = componentY + component->height;
                    if (component->type == 9) {
                        temp2++;
                        temp1++;
                    }
                    drawBottom = clipBottom <= temp2 ? clipBottom : temp2;
                    drawRight = temp1 >= clipRight ? clipRight : temp1;
                }
                if (!component->if3 || (drawRight > drawLeft && drawTop < drawBottom)) {
                    int temp3 = 0;
                    int memory = 0;
                    int color = 0;
                    int cardMemory = 0;
                    int temp4 = 0;
                    int temp5 = 0;
                    int temp6 = 0;
                    int objId = 0;
                    if (component->clientCode != 0) {
                        if ((component->clientCode == 1337) || (component->clientCode == 1403 && GlRenderer::enabled)) {
                            InterfaceList::gameViewportComponent = component;
                            InterfaceList::viewportX = componentY;
                            gameSceneTooltipX = componentX;
                            ScriptRunner::renderGameScene(component->height, component->clientCode == 1403, componentX, component->width, componentY);
                            if (GlRenderer::enabled) {
                                GlRaster::setClip(clipLeft, clipTop, clipRight, clipBottom);
                            } else {
                                SoftwareRaster::setClip(clipLeft, clipTop, clipRight, clipBottom);
                            }
                            continue;
                        }
                        if (component->clientCode == 1338) {
                            if (!component->buildClickMask()) {
                                continue;
                            }
                            MiniMap::render(rectangle, componentY, componentX, component);
                            if (GlRenderer::enabled) {
                                GlRaster::setClip(clipLeft, clipTop, clipRight, clipBottom);
                            } else {
                                SoftwareRaster::setClip(clipLeft, clipTop, clipRight, clipBottom);
                            }
                            if ((MiniMap::state != 0 && MiniMap::state != 3) || isMenuOpen || (drawLeft > ScriptRunner::interfaceMouseX) || (ScriptRunner::interfaceMouseY < drawTop) || (ScriptRunner::interfaceMouseX >= drawRight) || (drawBottom <= ScriptRunner::interfaceMouseY)) {
                                continue;
                            }
                            temp1 = ScriptRunner::interfaceMouseX - componentX;
                            temp2 = ScriptRunner::interfaceMouseY - componentY;
                            temp3 = component->clickMaskStart[temp2];
                            if ((temp1 < temp3) || (temp1 > temp3 + component->clickMaskWidth[temp2])) {
                                continue;
                            }
                            temp2 -= component->height / 2;
                            memory = (jvm::d2i(Camera::yawTarget) + MiniMap::compassAngleOffset) & 0x7FF;
                            temp1 -= component->width / 2;
                            color = MathUtils::sin[memory];
                            cardMemory = MathUtils::cos[memory];
                            color = ((MiniMap::zoomOffset + 256) * color) >> 8;
                            cardMemory = ((MiniMap::zoomOffset + 256) * cardMemory) >> 8;
                            objId = (cardMemory * temp2 - color * temp1) >> 11;
                            temp4 = (temp2 * color + temp1 * cardMemory) >> 11;
                            temp5 = (PlayerList::self->xFine + temp4) >> 7;
                            temp6 = (PlayerList::self->yFine - objId) >> 7;
                            if (MiniMenu::isTargeting && (MiniMenu::targetMask & 0x40) != 0) {
                                jvm::Ref<Component> targetComponent = InterfaceList::getComponent(MiniMenu::targetInterfaceId, MiniMenu::targetChildId);
                                if (targetComponent == nullptr) {
                                    MiniMenu::cancelTargeting();
                                } else {
                                    MiniMenu::add(MiniMenu::targetCursorId, INT64_C(1), MiniMenu::ARROW_SUFFIX, temp5, (int16_t)11, MiniMenu::targetVerb, temp6);
                                }
                                continue;
                            }
                            if (client::game == 1) {
                                MiniMenu::add(-1, INT64_C(1), JagString::EMPTY, temp5, (int16_t)36, LocalizedText::FACEHERE, temp6);
                            }
                            MiniMenu::add(-1, INT64_C(1), JagString::EMPTY, temp5, (int16_t)60, MiniMenu::walkText, temp6);
                            continue;
                        }
                        if (component->clientCode == 1339) {
                            if (component->buildClickMask()) {
                                renderCompass(componentX, componentY, component, rectangle);
                                if (GlRenderer::enabled) {
                                    GlRaster::setClip(clipLeft, clipTop, clipRight, clipBottom);
                                } else {
                                    SoftwareRaster::setClip(clipLeft, clipTop, clipRight, clipBottom);
                                }
                            }
                            continue;
                        }
                        if (component->clientCode == 1400) {
                            WorldMap::render(componentX, componentY, component->height, component->width);
                            InterfaceList::rectangleDirty[rectangle] = true;
                            InterfaceList::rectangleRedraw[rectangle] = true;
                            if (GlRenderer::enabled) {
                                GlRaster::setClip(clipLeft, clipTop, clipRight, clipBottom);
                            } else {
                                SoftwareRaster::setClip(clipLeft, clipTop, clipRight, clipBottom);
                            }
                            continue;
                        }
                        if (component->clientCode == 1401) {
                            renderWorldMapOverview(componentX, component->height, component->width, componentY);
                            InterfaceList::rectangleDirty[rectangle] = true;
                            InterfaceList::rectangleRedraw[rectangle] = true;
                            if (GlRenderer::enabled) {
                                GlRaster::setClip(clipLeft, clipTop, clipRight, clipBottom);
                            } else {
                                SoftwareRaster::setClip(clipLeft, clipTop, clipRight, clipBottom);
                            }
                            continue;
                        }
                        if (component->clientCode == 1402) {
                            if (!GlRenderer::enabled) {
                                Flames::render(componentX, componentY);
                                InterfaceList::rectangleDirty[rectangle] = true;
                                InterfaceList::rectangleRedraw[rectangle] = true;
                            }
                            continue;
                        }
                        if (component->clientCode == 1405) {
                            (void)0;
                            InterfaceList::rectangleDirty[rectangle] = true;
                            InterfaceList::rectangleRedraw[rectangle] = true;
                            if (!Cheat::displayFps) {
                                continue;
                            }
                            temp1 = component->width + componentX;
                            temp2 = componentY + 15;
                            Fonts::p12Full->renderRight(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{Cheat::DEBUG_FPS2, JagString::parseInt(jvm::d2i(GameShell::framesPerSecond))}), temp1, temp2, 16776960, 0);
                            temp2 += 15;
                            jvm::Ref<jext::java_lang_Runtime> runtime = nullptr;
                            memory = (int)(([&]() -> int64_t { int64_t seq1 = jvm::runtimeTotalMemory(); return seq1 - jvm::runtimeFreeMemory(); }()) / INT64_C(1024) / INT64_C(1024));
                            color = 16776960;
                            if (memory > 128) {
                                color = 16711680;
                            }
                            Fonts::p12Full->renderRight(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{Cheat::DEBUG_MEM, JagString::parseInt(memory), Cheat::DEBUG_MEM_UNIT}), temp1, temp2, color, 0);
                            temp2 += 15;
                            if (GlRenderer::enabled) {
                                color = 16776960;
                                cardMemory = (GlCleaner::onCardTexture + GlCleaner::onCardGeometry + GlCleaner::onCard2d) / 1024 / 1024;
                                if (cardMemory > 64) {
                                    color = 16711680;
                                }
                                Fonts::p12Full->renderRight(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{Cheat::DEBUG_CARD, JagString::parseInt(cardMemory), Cheat::DEBUG_MEM_UNIT}), temp1, temp2, color, 0);
                                temp2 += 15;
                            }
                            cardMemory = 0;
                            objId = 0;
                            temp4 = 0;
                            for (temp5 = 0; temp5 < 28; temp5++) {
                                cardMemory += client::js5Providers[temp5]->getIndexSize();
                                temp4 += client::js5Providers[temp5]->getVerifiedGroups();
                                objId += client::js5Providers[temp5]->getTotalVerifiedGroups();
                            }
                            temp6 = jvm::idiv(temp4 * 10000, cardMemory);
                            temp5 = jvm::idiv(objId * 100, cardMemory);
                            jvm::Ref<JagString> cacheStatText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{Cheat::DEBUG_CAHE, StringUtils::formatNumber(0, true, 2, (int64_t)temp6), CACHE_STAT_SEPARATOR, JagString::parseInt(temp5), CACHE_STAT_SUFFIX});
                            Fonts::p11Full->renderRight(cacheStatText, temp1, temp2, 16776960, 0);
                            temp2 += 12;
                            InterfaceList::rectangleDirty[rectangle] = true;
                            InterfaceList::rectangleRedraw[rectangle] = true;
                            continue;
                        }
                        if (component->clientCode == 1406) {
                            tooltipRenderY = componentY;
                            LoginManager::tooltipComponent = component;
                            tooltipRenderX = componentX;
                            continue;
                        }
                    }
                    // PadFocus is not in Java
                    if (component->type == 0 && component->noClickThrough) PadFocus::cover(drawLeft, drawTop, drawRight, drawBottom);
                    PadFocus::found(component, componentX, componentY, drawLeft, drawTop, drawRight, drawBottom);
                    if (!isMenuOpen) {
                        if (component->type == 0 && component->noClickThrough && ScriptRunner::interfaceMouseX >= drawLeft && ScriptRunner::interfaceMouseY >= drawTop && ScriptRunner::interfaceMouseX < drawRight && drawBottom > ScriptRunner::interfaceMouseY && !Cheat::qaOpTest) {
                            MiniMenu::size = 1;
                            MiniMenu::cursors[0] = MiniMenu::defaultCursorId;
                            MiniMenu::ops[0] = LocalizedText::CANCEL;
                            MiniMenu::opBases[0] = JagString::EMPTY;
                            MiniMenu::actions[0] = (int16_t)1005;
                        }
                        if (drawLeft <= ScriptRunner::interfaceMouseX && drawTop <= ScriptRunner::interfaceMouseY && drawRight > ScriptRunner::interfaceMouseX && drawBottom > ScriptRunner::interfaceMouseY) {
                            MiniMenu::addComponentEntries(ScriptRunner::interfaceMouseY - componentY, -componentX + ScriptRunner::interfaceMouseX, component);
                        }
                    }
                    if (component->type == 0) {
                        if (!component->if3 && InterfaceList::isHidden(component) && InterfaceList::hoveredComponent != component) {
                            continue;
                        }
                        if (!component->if3) {
                            if (component->scrollMaxV - component->height < component->scrollY) {
                                component->scrollY = component->scrollMaxV - component->height;
                            }
                            if (component->scrollY < 0) {
                                component->scrollY = 0;
                            }
                        }
                        renderComponent(drawLeft, componentY - component->scrollY, -component->scrollX + componentX, components, drawRight, component->id, drawTop, drawBottom, rectangle);
                        if (component->createdComponents != nullptr) {
                            renderComponent(drawLeft, componentY - component->scrollY, -component->scrollX + componentX, component->createdComponents, drawRight, component->id, drawTop, drawBottom, rectangle);
                        }
                        jvm::Ref<ComponentPointer> openInterface = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->get((int64_t)component->id));
                        if (openInterface != nullptr) {
                            if (openInterface->type == 0 && !isMenuOpen && ScriptRunner::interfaceMouseX >= drawLeft && drawTop <= ScriptRunner::interfaceMouseY && drawRight > ScriptRunner::interfaceMouseX && ScriptRunner::interfaceMouseY < drawBottom && !Cheat::qaOpTest) {
                                MiniMenu::ops[0] = LocalizedText::CANCEL;
                                MiniMenu::size = 1;
                                MiniMenu::cursors[0] = MiniMenu::defaultCursorId;
                                MiniMenu::actions[0] = (int16_t)1005;
                                MiniMenu::opBases[0] = JagString::EMPTY;
                            }
                            if (openInterface->type == 0) {
                                PadFocus::cover(drawLeft, drawTop, drawRight, drawBottom);
                                PadFocus::window(true);
                            }
                            renderInterface(openInterface->interfaceId, drawLeft, drawRight, componentX, rectangle, drawBottom, drawTop, componentY);
                            if (openInterface->type == 0) PadFocus::window(false);
                        }
                        if (GlRenderer::enabled) {
                            GlRaster::setClip(clipLeft, clipTop, clipRight, clipBottom);
                        } else {
                            SoftwareRaster::setClip(clipLeft, clipTop, clipRight, clipBottom);
                            Rasteriser::prepare();
                        }
                    }
                    if (InterfaceList::rectangleDirtySnapshot[rectangle] || (Cheat::rectDebug > 1)) {
                        if (component->type == 0 && !component->if3 && component->scrollMaxV > component->height) {
                            renderScrollbar(component->scrollY, component->scrollMaxV, component->width + componentX, componentY, component->height);
                        }
                        if (component->type != 1) {
                            if (component->type == 2) {
                                temp1 = 0;
                                for (temp2 = 0; temp2 < component->baseHeight; temp2++) {
                                    for (temp3 = 0; temp3 < component->baseWidth; temp3++) {
                                        int y = componentY + temp2 * (component->invMarginY + 32);
                                        int x = (component->invMarginX + 32) * temp3 + componentX;
                                        if (temp1 < 20) {
                                            y += component->invOffsetY[temp1];
                                            x += component->invOffsetX[temp1];
                                        }
                                        if (component->objTypes[temp1] > 0) {
                                            objId = component->objTypes[temp1] - 1;
                                            if ((clipLeft < x + 32 && x < clipRight && clipTop < y + 32 && y < clipBottom) || (component == InterfaceList::clickedInventoryComponent && InterfaceList::mouseOverInventoryObjectIndex == temp1)) {
                                                jvm::Ref<Sprite> sprite;
                                                if (MiniMenu::itemTargetMode == 1 && MiniMenu::selectedObjSlot == temp1 && component->id == MiniMap::selectedComponentId) {
                                                    sprite = Inv::getObjectSprite(2, objId, component->objDrawText, component->objCounts[temp1], 0);
                                                } else {
                                                    sprite = Inv::getObjectSprite(1, objId, component->objDrawText, component->objCounts[temp1], 3153952);
                                                }
                                                if (Rasteriser::textureHasTransparency) {
                                                    InterfaceList::rectangleDirty[rectangle] = true;
                                                }
                                                if (sprite == nullptr) {
                                                    InterfaceList::redraw(component);
                                                } else if (InterfaceList::clickedInventoryComponent == component && temp1 == InterfaceList::mouseOverInventoryObjectIndex) {
                                                    int dragX = Mouse::lastMouseX - InterfaceList::clickedInventoryComponentX;
                                                    int dragY = Mouse::lastMouseY - InterfaceList::clickedInventoryComponentY;
                                                    if (dragY < 5 && dragY > -5) {
                                                        dragY = 0;
                                                    }
                                                    if (dragX < 5 && dragX > -5) {
                                                        dragX = 0;
                                                    }
                                                    if (InterfaceList::clickedInventoryComponentCycle < 5) {
                                                        dragX = 0;
                                                        dragY = 0;
                                                    }
                                                    sprite->renderAlpha(x + dragX, y + dragY, 128);
                                                    if (layer != -1) {
                                                        jvm::Ref<Component> scrollParent = components[layer & 0xFFFF];
                                                        int top = 0;
                                                        int bottom = 0;
                                                        if (GlRenderer::enabled) {
                                                            bottom = GlRaster::clipBottom;
                                                            top = GlRaster::clipTop;
                                                        } else {
                                                            top = SoftwareRaster::clipTop;
                                                            bottom = SoftwareRaster::clipBottom;
                                                        }
                                                        int scrollAmount = 0;
                                                        if (top > dragY + y && scrollParent->scrollY > 0) {
                                                            scrollAmount = Protocol::sceneDelta * (top - dragY - y) / 3;
                                                            if (scrollAmount > Protocol::sceneDelta * 10) {
                                                                scrollAmount = Protocol::sceneDelta * 10;
                                                            }
                                                            if (scrollAmount > scrollParent->scrollY) {
                                                                scrollAmount = scrollParent->scrollY;
                                                            }
                                                            scrollParent->scrollY -= scrollAmount;
                                                            InterfaceList::clickedInventoryComponentY += scrollAmount;
                                                            InterfaceList::redraw(scrollParent);
                                                        }
                                                        if (bottom < dragY + y + 32 && scrollParent->scrollY < scrollParent->scrollMaxV - scrollParent->height) {
                                                            scrollAmount = (y + dragY + 32 - bottom) * Protocol::sceneDelta / 3;
                                                            if (scrollAmount > Protocol::sceneDelta * 10) {
                                                                scrollAmount = Protocol::sceneDelta * 10;
                                                            }
                                                            if (scrollParent->scrollMaxV - scrollParent->scrollY - scrollParent->height < scrollAmount) {
                                                                scrollAmount = scrollParent->scrollMaxV - scrollParent->height - scrollParent->scrollY;
                                                            }
                                                            scrollParent->scrollY += scrollAmount;
                                                            InterfaceList::clickedInventoryComponentY -= scrollAmount;
                                                            InterfaceList::redraw(scrollParent);
                                                        }
                                                    }
                                                } else if (component == MiniMenu::pressedInventoryComponent && temp1 == MiniMenu::pressedSlotIndex) {
                                                    sprite->renderAlpha(x, y, 128);
                                                } else {
                                                    sprite->render(x, y);
                                                }
                                            }
                                        } else if (component->invSprite != nullptr && temp1 < 20) {
                                            jvm::Ref<Sprite> invSprite = component->getInvSprite(temp1);
                                            if (invSprite != nullptr) {
                                                invSprite->render(x, y);
                                            } else if (Component::loadFailed) {
                                                InterfaceList::redraw(component);
                                            }
                                        }
                                        temp1++;
                                    }
                                }
                                (void)0;
                            } else if (component->type == 3) {
                                if (isTrue(component)) {
                                    temp1 = component->activeColor;
                                    if (InterfaceList::hoveredComponent == component && component->activeOverColor != 0) {
                                        temp1 = component->activeOverColor;
                                    }
                                } else {
                                    temp1 = component->color;
                                    if (component == InterfaceList::hoveredComponent && component->overColor != 0) {
                                        temp1 = component->overColor;
                                    }
                                }
                                if (alpha == 0) {
                                    if (component->filled) {
                                        if (GlRenderer::enabled) {
                                            GlRaster::fillRect(componentX, componentY, component->width, component->height, temp1);
                                        } else {
                                            SoftwareRaster::fillRect(componentX, componentY, component->width, component->height, temp1);
                                        }
                                    } else if (GlRenderer::enabled) {
                                        GlRaster::drawRect(componentX, componentY, component->width, component->height, temp1);
                                    } else {
                                        SoftwareRaster::drawRect(componentX, componentY, component->width, component->height, temp1);
                                    }
                                } else if (component->filled) {
                                    if (GlRenderer::enabled) {
                                        GlRaster::fillRectAlpha(componentX, componentY, component->width, component->height, temp1, 256 - (alpha & 0xFF));
                                    } else {
                                        SoftwareRaster::fillRectAlpha(componentX, componentY, component->width, component->height, temp1, 256 - (alpha & 0xFF));
                                    }
                                } else if (GlRenderer::enabled) {
                                    GlRaster::drawRectAlpha(componentX, componentY, component->width, component->height, temp1, 256 - (alpha & 0xFF));
                                } else {
                                    SoftwareRaster::drawRectAlpha(componentX, componentY, component->width, component->height, temp1, 256 - (alpha & 0xFF));
                                }
                                (void)0;
                            } else {
                                jvm::Ref<Font> font;
                                if (component->type == 4) {
                                    font = component->getFont(Sprites::nameIcons);
                                    if (font != nullptr) {
                                        jvm::Ref<JagString> displayText = component->text;
                                        if (isTrue(component)) {
                                            temp2 = component->activeColor;
                                            if (InterfaceList::hoveredComponent == component && component->activeOverColor != 0) {
                                                temp2 = component->activeOverColor;
                                            }
                                            if (component->activeText->length() > 0) {
                                                displayText = component->activeText;
                                            }
                                        } else {
                                            temp2 = component->color;
                                            if (InterfaceList::hoveredComponent == component && component->overColor != 0) {
                                                temp2 = component->overColor;
                                            }
                                        }
                                        if (component->if3 && component->objId != -1) {
                                            jvm::Ref<ObjType> objType = ObjTypeList::get(component->objId);
                                            displayText = objType->name;
                                            if (displayText == nullptr) {
                                                displayText = MiniMenu::NULL_;
                                            }
                                            if (((objType->stackable == 1) || (component->objCount != 1)) && component->objCount != -1) {
                                                displayText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::COLOR_ITEM_ORANGE, displayText, JagString::CLOSE_COLOR_TIMES, formatItemCount(component->objCount)});
                                            }
                                        }
                                        if (pleaseWaitComponent == component) {
                                            temp2 = component->color;
                                            displayText = LocalizedText::PLEASEWAIT;
                                        }
                                        if (!component->if3) {
                                            displayText = interpolate(component, displayText);
                                        }
                                        font->drawInterfaceText(displayText, componentX, componentY, component->width, component->height, temp2, component->shadowed ? 0 : -1, component->halign, component->valign, component->vpadding);
                                        (void)0;
                                    } else if (Component::loadFailed) {
                                        InterfaceList::redraw(component);
                                    }
                                } else if (component->type == 5) {
                                    jvm::Ref<Sprite> sprite = nullptr;
                                    if (component->if3) {
                                        if (component->objId == -1) {
                                            sprite = component->getSprite(false);
                                        } else {
                                            sprite = Inv::getObjectSprite(component->outlineThickness, component->objId, component->objDrawText, component->objCount, component->shadowColor);
                                        }
                                        if (sprite != nullptr) {
                                            temp2 = sprite->innerWidth;
                                            temp3 = sprite->innerHeight;
                                            if (component->spriteTiling) {
                                                memory = jvm::idiv((temp2 + component->width - 1), temp2);
                                                color = jvm::idiv((component->height + temp3 - 1), temp3);
                                                if (GlRenderer::enabled) {
                                                    GlRaster::setClipRegion(componentX, componentY, component->width + componentX, component->height + componentY);
                                                    bool widthPow2 = IntUtils::isPowerOfTwo(sprite->width);
                                                    bool heightPow2 = IntUtils::isPowerOfTwo(sprite->height);
                                                    jvm::Ref<GlSprite> glSprite = jvm::jcast<GlSprite>(sprite);
                                                    if (widthPow2 && heightPow2) {
                                                        if (alpha == 0) {
                                                            glSprite->renderTiled(componentX, componentY, memory, color);
                                                        } else {
                                                            glSprite->renderTiledAlpha(componentX, componentY, 256 - (alpha & 0xFF), memory, color);
                                                        }
                                                        (void)0;
                                                    } else if (widthPow2) {
                                                        for (temp5 = 0; temp5 < color; temp5++) {
                                                            if (alpha == 0) {
                                                                glSprite->renderTiled(componentX, temp5 * temp3 + componentY, memory, 1);
                                                            } else {
                                                                glSprite->renderTiledAlpha(componentX, componentY + temp5 * temp3, -(alpha & 0xFF) + 256, memory, 1);
                                                            }
                                                        }
                                                        (void)0;
                                                    } else if (heightPow2) {
                                                        for (temp5 = 0; temp5 < memory; temp5++) {
                                                            if (alpha == 0) {
                                                                glSprite->renderTiled(temp2 * temp5 + componentX, componentY, 1, color);
                                                            } else {
                                                                glSprite->renderTiledAlpha(temp2 * temp5 + componentX, componentY, 256 - (alpha & 0xFF), 1, color);
                                                            }
                                                        }
                                                        (void)0;
                                                    } else {
                                                        for (temp5 = 0; temp5 < memory; temp5++) {
                                                            for (temp6 = 0; temp6 < color; temp6++) {
                                                                if (alpha == 0) {
                                                                    sprite->render(componentX + temp2 * temp5, temp3 * temp6 + componentY);
                                                                } else {
                                                                    sprite->renderAlpha(temp5 * temp2 + componentX, temp3 * temp6 + componentY, 256 - (alpha & 0xFF));
                                                                }
                                                            }
                                                        }
                                                        (void)0;
                                                    }
                                                    GlRaster::setClip(clipLeft, clipTop, clipRight, clipBottom);
                                                } else {
                                                    SoftwareRaster::shrinkClip(componentX, componentY, componentX + component->width, componentY - -component->height);
                                                    for (cardMemory = 0; cardMemory < memory; cardMemory++) {
                                                        for (temp4 = 0; temp4 < color; temp4++) {
                                                            if (component->angle2d != 0) {
                                                                sprite->renderAngled(componentY + temp3 * temp4 + temp3 / 2, component->angle2d, 4096, cardMemory * temp2 + componentX + temp2 / 2);
                                                            } else if (alpha == 0) {
                                                                sprite->render(cardMemory * temp2 + componentX, temp3 * temp4 + componentY);
                                                            } else {
                                                                sprite->renderAlpha(cardMemory * temp2 + componentX, componentY + temp4 * temp3, 256 - (alpha & 0xFF));
                                                            }
                                                        }
                                                    }
                                                    (void)0;
                                                    SoftwareRaster::setClip(clipLeft, clipTop, clipRight, clipBottom);
                                                }
                                            } else {
                                                memory = jvm::idiv(component->width * 4096, temp2);
                                                if (component->angle2d != 0) {
                                                    sprite->renderAngled(componentY + component->height / 2, component->angle2d, memory, componentX + component->width / 2);
                                                } else if (alpha != 0) {
                                                    sprite->renderAlpha(componentX, componentY, component->width, component->height, 256 - (alpha & 0xFF));
                                                } else if (temp2 == component->width && temp3 == component->height) {
                                                    sprite->render(componentX, componentY);
                                                } else {
                                                    sprite->renderResized(componentX, componentY, component->width, component->height);
                                                }
                                                (void)0;
                                            }
                                        } else if (Component::loadFailed) {
                                            InterfaceList::redraw(component);
                                        }
                                    } else {
                                        sprite = component->getSprite(isTrue(component));
                                        if (sprite != nullptr) {
                                            sprite->render(componentX, componentY);
                                        } else if (Component::loadFailed) {
                                            InterfaceList::redraw(component);
                                        }
                                    }
                                } else {
                                    jvm::Ref<ObjType> objDef;
                                    if (component->type == 6) {
                                        bool active = isTrue(component);
                                        jvm::Ref<Model> model = nullptr;
                                        if (active) {
                                            temp2 = component->activeModelSeqId;
                                        } else {
                                            temp2 = component->modelSeqId;
                                        }
                                        memory = 0;
                                        if (component->objId != -1) {
                                            objDef = ObjTypeList::get(component->objId);
                                            if (objDef != nullptr) {
                                                objDef = objDef->getCountVariant(component->objCount);
                                                jvm::Ref<SeqType> seqType = temp2 == -1 ? jvm::Ref<SeqType>() : SeqTypeList::get(temp2);
                                                model = objDef->getModel(component->seqNextFrame, component->seqCycle, seqType, 1, component->seqFrame);
                                                if (model == nullptr) {
                                                    InterfaceList::redraw(component);
                                                } else {
                                                    memory = -model->getMinY() / 2;
                                                }
                                            }
                                        } else if (component->modelType == 5) {
                                            if (component->modelId == -1) {
                                                model = PlayerAppearance::DEFAULT->getBodyModel(nullptr, -1, nullptr, nullptr, 0, -1, 0, -1, -1);
                                            } else {
                                                color = component->modelId & 0x7FF;
                                                if (color == PlayerList::selfId) {
                                                    color = 2047;
                                                }
                                                jvm::Ref<Player> player = PlayerList::players[color];
                                                jvm::Ref<SeqType> playerSeqType = temp2 == -1 ? jvm::Ref<SeqType>() : SeqTypeList::get(temp2);
                                                if (player != nullptr && (int)player->username->encode37() << 11 == (component->modelId & -2048)) {
                                                    model = player->appearance->getBodyModel(nullptr, -1, nullptr, playerSeqType, 0, -1, 0, component->seqFrame, 0);
                                                }
                                            }
                                        } else if (temp2 == -1) {
                                            model = component->getModel(-1, nullptr, -1, 0, active, PlayerList::self->appearance);
                                            if (model == nullptr && Component::loadFailed) {
                                                InterfaceList::redraw(component);
                                            }
                                        } else {
                                            jvm::Ref<SeqType> seqType = SeqTypeList::get(temp2);
                                            model = component->getModel(component->seqNextFrame, seqType, component->seqFrame, component->seqCycle, active, PlayerList::self->appearance);
                                            if (model == nullptr && Component::loadFailed) {
                                                InterfaceList::redraw(component);
                                            }
                                        }
                                        if (model != nullptr) {
                                            if (component->modelViewportWidth > 0) {
                                                color = jvm::idiv((component->width << 8), component->modelViewportWidth);
                                            } else {
                                                color = 256;
                                            }
                                            if (component->modelViewportHeight <= 0) {
                                                cardMemory = 256;
                                            } else {
                                                cardMemory = jvm::idiv((component->height << 8), component->modelViewportHeight);
                                            }
                                            temp4 = componentX + component->width / 2 + ((color * component->modelOriginX) >> 8);
                                            objId = component->height / 2 + componentY + ((cardMemory * component->modelOriginY) >> 8);
                                            if (GlRenderer::enabled) {
                                                if (component->modelOrtho) {
                                                    GlRenderer::setupModelPreview(temp4, objId, component->modelZoom, (int)component->modelViewAngle, color, cardMemory);
                                                } else {
                                                    GlRenderer::setFullscreenCamera(temp4, objId, color, cardMemory);
                                                    GlRenderer::setDepthBias((float)component->modelNearClip, (float)component->modelViewAngle * 1.5f);
                                                }
                                                GlRenderer::restoreLighting();
                                                GlRenderer::setDepthTestEnabled(true);
                                                GlRenderer::setFogEnabled(false);
                                                FogManager::init(Preferences::brightness);
                                                if (ScriptRunner::glSceneNeedsRender) {
                                                    GlRaster::resetClipRegion();
                                                    GlRenderer::clearDepthBuffer();
                                                    GlRaster::setClip(clipLeft, clipTop, clipRight, clipBottom);
                                                    ScriptRunner::glSceneNeedsRender = false;
                                                }
                                                if (component->modelTransparent) {
                                                    GlRenderer::disableDepthMask();
                                                }
                                                temp5 = (MathUtils::sin[component->modelXAngle] * component->modelZoom) >> 16;
                                                temp6 = (component->modelZoom * MathUtils::cos[component->modelXAngle]) >> 16;
                                                if (component->if3) {
                                                    model->setCamera(component->modelYAngle, component->modelYOffset, component->modelXAngle, component->modelXOffset, component->modelZOffset + temp5 + memory, component->modelZOffset + temp6, INT64_C(-1));
                                                } else {
                                                    model->setCamera(component->modelYAngle, 0, component->modelXAngle, 0, temp5, temp6, INT64_C(-1));
                                                }
                                                if (component->modelTransparent) {
                                                    GlRenderer::enableDepthMask();
                                                }
                                            } else {
                                                Rasteriser::setBounds(temp4, objId);
                                                temp5 = (MathUtils::sin[component->modelXAngle] * component->modelZoom) >> 16;
                                                temp6 = (component->modelZoom * MathUtils::cos[component->modelXAngle]) >> 16;
                                                if (!component->if3) {
                                                    model->setCamera(component->modelYAngle, 0, component->modelXAngle, 0, temp5, temp6, INT64_C(-1));
                                                } else if (component->modelOrtho) {
                                                    (jvm::jcast<SoftwareModel>(model))->renderOnInterface(component->modelYAngle, component->modelYOffset, component->modelXAngle, component->modelXOffset, component->modelZOffset + memory + temp5, temp6 + component->modelZOffset, component->modelZoom);
                                                } else {
                                                    model->setCamera(component->modelYAngle, component->modelYOffset, component->modelXAngle, component->modelXOffset, component->modelZOffset + temp5 + memory, temp6 + component->modelZOffset, INT64_C(-1));
                                                }
                                                Rasteriser::prepareOffsets();
                                            }
                                        }
                                        (void)0;
                                    } else {
                                        if (component->type == 7) {
                                            font = component->getFont(Sprites::nameIcons);
                                            if (font == nullptr) {
                                                if (Component::loadFailed) {
                                                    InterfaceList::redraw(component);
                                                }
                                                continue;
                                            }
                                            temp2 = 0;
                                            for (temp3 = 0; temp3 < component->baseHeight; temp3++) {
                                                for (memory = 0; memory < component->baseWidth; memory++) {
                                                    if (component->objTypes[temp2] > 0) {
                                                        objDef = ObjTypeList::get(component->objTypes[temp2] - 1);
                                                        jvm::Ref<JagString> itemText;
                                                        if (objDef->stackable != 1 && component->objCounts[temp2] == 1) {
                                                            itemText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::COLOR_ITEM_ORANGE, objDef->name, JagString::CLOSE_COLOR});
                                                        } else {
                                                            itemText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MiniMenu::COLOR_ITEM_ORANGE, objDef->name, JagString::CLOSE_COLOR_TIMES, formatItemCount(component->objCounts[temp2])});
                                                        }
                                                        temp4 = componentX + memory * (component->invMarginX + 115);
                                                        objId = (component->invMarginY + 12) * temp3 + componentY;
                                                        if (component->halign == 0) {
                                                            font->renderLeft(itemText, temp4, objId, component->color, component->shadowed ? 0 : -1);
                                                        } else if (component->halign == 1) {
                                                            font->renderCenter(itemText, temp4 + 57, objId, component->color, component->shadowed ? 0 : -1);
                                                        } else {
                                                            font->renderRight(itemText, temp4 + 115 - 1, objId, component->color, component->shadowed ? 0 : -1);
                                                        }
                                                    }
                                                    temp2++;
                                                }
                                            }
                                            (void)0;
                                        }
                                        if (component->type == 8 && Protocol::tooltipComponent == component && Protocol::tooltipTimer == TOOLTIP_DISPLAY_DELAY) {
                                            temp2 = 0;
                                            temp1 = 0;
                                            jvm::Ref<JagString> tooltipText = component->text;
                                            jvm::Ref<Font> tooltipFont = Fonts::p12Full;
                                            tooltipText = interpolate(component, tooltipText);
                                            jvm::Ref<JagString> tooltipLine;
                                            while (tooltipText->length() > 0) {
                                                cardMemory = tooltipText->indexOf(JagString::LINE_BREAK);
                                                if (cardMemory == -1) {
                                                    tooltipLine = tooltipText;
                                                    tooltipText = JagString::EMPTY;
                                                } else {
                                                    tooltipLine = tooltipText->substring(cardMemory, 0);
                                                    tooltipText = tooltipText->substring(cardMemory + 4);
                                                }
                                                temp4 = tooltipFont->getStringWidth(tooltipLine);
                                                temp2 += tooltipFont->lineHeight + 1;
                                                if (temp1 < temp4) {
                                                    temp1 = temp4;
                                                }
                                            }
                                            temp4 = componentY + component->height + 5;
                                            temp1 += 6;
                                            temp2 += 7;
                                            if (temp4 + temp2 > clipBottom) {
                                                temp4 = clipBottom - temp2;
                                            }
                                            cardMemory = componentX + component->width - temp1 - 5;
                                            if (cardMemory < componentX + 5) {
                                                cardMemory = componentX + 5;
                                            }
                                            if (temp1 + cardMemory > clipRight) {
                                                cardMemory = clipRight - temp1;
                                            }
                                            if (GlRenderer::enabled) {
                                                GlRaster::fillRect(cardMemory, temp4, temp1, temp2, 16777120);
                                                GlRaster::drawRect(cardMemory, temp4, temp1, temp2, 0);
                                            } else {
                                                SoftwareRaster::fillRect(cardMemory, temp4, temp1, temp2, 16777120);
                                                SoftwareRaster::drawRect(cardMemory, temp4, temp1, temp2, 0);
                                            }
                                            tooltipText = component->text;
                                            objId = temp4 + tooltipFont->lineHeight + 2;
                                            tooltipText = interpolate(component, tooltipText);
                                            while (tooltipText->length() > 0) {
                                                temp5 = tooltipText->indexOf(JagString::LINE_BREAK);
                                                if (temp5 == -1) {
                                                    tooltipLine = tooltipText;
                                                    tooltipText = JagString::EMPTY;
                                                } else {
                                                    tooltipLine = tooltipText->substring(temp5, 0);
                                                    tooltipText = tooltipText->substring(temp5 + 4);
                                                }
                                                tooltipFont->renderLeft(tooltipLine, cardMemory + 3, objId, 0, -1);
                                                objId += tooltipFont->lineHeight + 1;
                                            }
                                            (void)0;
                                        }
                                        if (component->type == 9) {
                                            if (component->lineFlipped) {
                                                temp3 = componentX + component->width;
                                                temp2 = componentY + component->height;
                                                memory = componentY;
                                            } else {
                                                temp2 = componentY;
                                                memory = componentY + component->height;
                                                temp3 = componentX + component->width;
                                            }
                                            if (component->lineWidth == 1) {
                                                if (GlRenderer::enabled) {
                                                    GlRaster::drawLine(componentX, temp2, temp3, memory, component->color);
                                                } else {
                                                    SoftwareRaster::drawLine(componentX, temp2, temp3, memory, component->color);
                                                }
                                            } else if (GlRenderer::enabled) {
                                                GlRaster::drawThickLine(componentX, temp2, temp3, memory, component->color, component->lineWidth);
                                            } else {
                                                SoftwareRaster::drawThickLine(componentX, temp2, temp3, memory, component->color, component->lineWidth);
                                            }
                                            (void)0;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

void Cs1ScriptRunner::renderInterface(int interfaceId, int clipLeft, int clipRight, int parentX, int rectangle, int clipBottom, int clipTop, int parentY) {
    if (InterfaceList::load(interfaceId)) {
        renderComponent(clipLeft, parentY, parentX, InterfaceList::components[interfaceId], clipRight, -1, clipTop, clipBottom, rectangle);
    } else if (rectangle == -1) {
        for (int i = 0; i < 100; i++) {
            InterfaceList::rectangleDirty[i] = true;
        }
    } else {
        InterfaceList::rectangleDirty[rectangle] = true;
    }
}

void Cs1ScriptRunner::renderTopLevelInterface() {
    deferredDragComponents = nullptr;
    PadFocus::begin();
    renderInterface(InterfaceList::topLevelInterface, 0, GameShell::canvasWidth, 0, -1, GameShell::canvasHeight, 0, 0);
    if (deferredDragComponents != nullptr) {
        renderComponent(0, deferredDragRenderY, deferredDragRenderX, deferredDragComponents, GameShell::canvasWidth, -1412584499, 0, GameShell::canvasHeight, dragParentComponent->rectangle);
        deferredDragComponents = nullptr;
    }
    PadFocus::end();
}

void Cs1ScriptRunner::renderCompass(int x, int y, jvm::Ref<Component> component, int rectangle) {
    if (GlRenderer::enabled) {
        GlRaster::setClip(x, y, component->width + x, component->height + y);
    }
    if (MiniMap::state >= 3) {
        if (GlRenderer::enabled) {
            jvm::Ref<Sprite> sprite = component->getSprite(false);
            if (sprite != nullptr) {
                sprite->render(x, y);
            }
        } else {
            SoftwareRaster::clearMaskedRegion(x, y, component->clickMaskStart, component->clickMaskWidth);
        }
    } else if (GlRenderer::enabled) {
        (jvm::jcast<GlSprite>(Sprites::compass))->renderRotatedTransparent(x, y, component->width, component->height, Sprites::compass->width / 2, Sprites::compass->height / 2, jvm::d2i(Camera::yawTarget), 256, jvm::jcast<GlSprite>(component->getSprite(false)));
    } else {
        (jvm::jcast<SoftwareSprite>(Sprites::compass))->renderRotated(x, y, component->width, component->height, Sprites::compass->width / 2, Sprites::compass->height / 2, jvm::d2i(Camera::yawTarget), component->clickMaskStart, component->clickMaskWidth);
    }
    InterfaceList::rectangleRedraw[rectangle] = true;
}

void Cs1ScriptRunner::renderScrollbar(int scrollY, int scrollMax, int x, int y, int height) {
    Sprites::scrollbars[0]->renderTransparent(x, y);
    Sprites::scrollbars[1]->renderTransparent(x, height + y - 16);
    int thumbHeight = jvm::idiv(height * (height - 32), scrollMax);
    if (thumbHeight < 8) {
        thumbHeight = 8;
    }
    int thumbY = jvm::idiv(scrollY * (height - thumbHeight - 32), (scrollMax - height));
    if (!GlRenderer::enabled) {
        SoftwareRaster::fillRect(x, y + 16, 16, height - 32, SCROLLBAR_TRACK_COLOR);
        SoftwareRaster::fillRect(x, thumbY + y + 16, 16, thumbHeight, SCROLLBAR_THUMB_COLOR);
        SoftwareRaster::drawVerticalLine(x, thumbY + y + 16, thumbHeight, SCROLLBAR_THUMB_HIGHLIGHT_COLOR);
        SoftwareRaster::drawVerticalLine(x + 1, thumbY + 16 + y, thumbHeight, SCROLLBAR_THUMB_HIGHLIGHT_COLOR);
        SoftwareRaster::drawHorizontalLine(x, y + thumbY + 16, 16, SCROLLBAR_THUMB_HIGHLIGHT_COLOR);
        SoftwareRaster::drawHorizontalLine(x, y + thumbY + 17, 16, SCROLLBAR_THUMB_HIGHLIGHT_COLOR);
        SoftwareRaster::drawVerticalLine(x + 15, thumbY + 16 + y, thumbHeight, SCROLLBAR_THUMB_SHADOW_COLOR);
        SoftwareRaster::drawVerticalLine(x + 14, y - -17 - -thumbY, thumbHeight - 1, SCROLLBAR_THUMB_SHADOW_COLOR);
        SoftwareRaster::drawHorizontalLine(x, thumbHeight + y + thumbY + 15, 16, SCROLLBAR_THUMB_SHADOW_COLOR);
        SoftwareRaster::drawHorizontalLine(x + 1, thumbHeight + y - (-thumbY + -14), 15, SCROLLBAR_THUMB_SHADOW_COLOR);
        return;
    }
    GlRaster::fillRect(x, y + 16, 16, height - 32, SCROLLBAR_TRACK_COLOR);
    GlRaster::fillRect(x, y + thumbY + 16, 16, thumbHeight, SCROLLBAR_THUMB_COLOR);
    GlRaster::drawVerticalLine(x, thumbY + y + 16, thumbHeight, SCROLLBAR_THUMB_HIGHLIGHT_COLOR);
    GlRaster::drawVerticalLine(x + 1, thumbY + 16 + y, thumbHeight, SCROLLBAR_THUMB_HIGHLIGHT_COLOR);
    GlRaster::drawHorizontalLine(x, thumbY + y + 16, 16, SCROLLBAR_THUMB_HIGHLIGHT_COLOR);
    GlRaster::drawHorizontalLine(x, thumbY + y + 17, 16, SCROLLBAR_THUMB_HIGHLIGHT_COLOR);
    GlRaster::drawVerticalLine(x + 15, y + (16 - -thumbY), thumbHeight, SCROLLBAR_THUMB_SHADOW_COLOR);
    GlRaster::drawVerticalLine(x + 14, y - -thumbY + 17, thumbHeight - 1, SCROLLBAR_THUMB_SHADOW_COLOR);
    GlRaster::drawHorizontalLine(x, thumbHeight + y + thumbY + 15, 16, SCROLLBAR_THUMB_SHADOW_COLOR);
    GlRaster::drawHorizontalLine(x + 1, y + 14 - -thumbY + thumbHeight, 15, SCROLLBAR_THUMB_SHADOW_COLOR);
}

void Cs1ScriptRunner::applyClientCode(jvm::Ref<Component> component) {
    int clientCode = component->clientCode;
    if (clientCode == 324) {
        if (cachedDefaultSpriteId == -1) {
            cachedDefaultSpriteId = component->spriteId;
            cachedActiveSpriteId = component->activeSpriteId;
        }
        if (PlayerAppearance::DEFAULT->gender) {
            component->spriteId = cachedDefaultSpriteId;
        } else {
            component->spriteId = cachedActiveSpriteId;
        }
    } else if (clientCode == 325) {
        if (cachedDefaultSpriteId == -1) {
            cachedActiveSpriteId = component->activeSpriteId;
            cachedDefaultSpriteId = component->spriteId;
        }
        if (PlayerAppearance::DEFAULT->gender) {
            component->spriteId = cachedActiveSpriteId;
        } else {
            component->spriteId = cachedDefaultSpriteId;
        }
    } else if (clientCode == 327) {
        component->modelXAngle = 150;
        component->modelYAngle = jvm::d2i((std::sin((double)client::loop / 40.0) * 256.0)) & 0x7FF;
        component->modelType = 5;
        component->modelId = -1;
    } else if (clientCode == 328) {
        if (PlayerList::self->username == nullptr) {
            component->modelId = 0;
        } else {
            component->modelXAngle = 150;
            component->modelYAngle = jvm::d2i((std::sin((double)client::loop / 40.0) * 256.0)) & 0x7FF;
            component->modelType = 5;
            component->modelId = ((int)PlayerList::self->username->encode37() << 11) + 2047;
            component->seqNextFrame = PlayerList::self->movementSeqNextFrame;
            component->seqCycle = 0;
            component->modelSeqId = PlayerList::self->movementSeqId;
            component->seqFrame = PlayerList::self->movementSeqFrame;
        }
    }
}

jvm::Ref<JagString> Cs1ScriptRunner::formatItemCount(int count) {
    jvm::Ref<JagString> str = JagString::parseInt(count);
    for (int i = str->length() - 3; i > 0; i -= 3) {
        str = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{str->substring(i, 0), JagString::COMMA, str->substring(i)});
    }
    if (str->length() > 9) {
        return JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{JagString::GREEN_COLOR_PREFIX, str->substring(str->length() - 8, 0), LocalizedText::MILLION_SHORT, MiniMenu::OPEN_PARENTHESIS, str, JagString::CLOSE_PAREN_CLOSE_COLOR});
    } else if (str->length() > 6) {
        return JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{JagString::WHITE_COLOR_PREFIX, str->substring(str->length() - 4, 0), LocalizedText::THOUSAND_SHORT, MiniMenu::OPEN_PARENTHESIS, str, JagString::CLOSE_PAREN_CLOSE_COLOR});
    } else {
        return JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{JagString::YELLOW_COLOR_PREFIX, str, JagString::CLOSE_COLOR});
    }
}

void Cs1ScriptRunner::renderWorldMapOverview(int x, int height, int width, int y) {
    if (GlRenderer::enabled) {
        GlRaster::setClip(x, y, width + x, height + y);
        GlRaster::fillRect(x, y, width, height, 0);
    } else {
        SoftwareRaster::setClip(x, y, width + x, y + height);
        SoftwareRaster::fillRect(x, y, width, height, 0);
    }
    if (WorldMap::loadPercentage < 100) {
        return;
    }
    if ((WorldMap::overviewSprite == nullptr) || (width != WorldMap::overviewSprite->width) || (WorldMap::overviewSprite->height != height)) {
        jvm::Ref<SoftwareSprite> softwareSprite = jvm::jnew<SoftwareSprite>(width, height);
        SoftwareRaster::setSize(softwareSprite->pixels, width, height);
        WorldMap::renderMapViewport(width, 0, WorldMap::width, 0, 0, WorldMap::length, height, 0);
        if (GlRenderer::enabled) {
            WorldMap::overviewSprite = jvm::jnew<GlSprite>(softwareSprite);
        } else {
            WorldMap::overviewSprite = softwareSprite;
        }
        if (GlRenderer::enabled) {
            SoftwareRaster::pixels = nullptr;
        } else {
            SoftwareRaster::frameBuffer->makeTarget();
        }
    }
    WorldMap::overviewSprite->drawPixels(x, y);
    int viewY = jvm::idiv(height * worldMapViewportY, WorldMap::length) + y;
    int viewH = jvm::idiv(WorldMap::viewportHeight * height, WorldMap::length);
    int viewX = x + jvm::idiv(width * worldMapViewportX, WorldMap::width);
    int viewW = jvm::idiv(width * WorldMap::viewportWidth, WorldMap::width);
    int color = 16711680;
    if (client::game == 1) {
        color = 16777215;
    }
    if (GlRenderer::enabled) {
        GlRaster::fillRectAlpha(viewX, viewY, viewW, viewH, color, 128);
        GlRaster::drawRect(viewX, viewY, viewW, viewH, color);
    } else {
        SoftwareRaster::fillRectAlpha(viewX, viewY, viewW, viewH, color, 128);
        SoftwareRaster::drawRect(viewX, viewY, viewW, viewH, color);
    }
    if (WorldMap::highlightPulseCount <= 0) {
        return;
    }
    int alpha = 0;
    if (mapHighlightPulseCounter > 10) {
        alpha = (20 - mapHighlightPulseCounter) * 25;
    } else {
        alpha = mapHighlightPulseCounter * 25;
    }
    for (jvm::Ref<MapElement> element = jvm::jcast<MapElement>(WorldMap::mapElements->head()); element != nullptr; element = jvm::jcast<MapElement>(WorldMap::mapElements->next())) {
        if (element->id == WorldMap::highlightedMapFunction) {
            int dotY = y + jvm::idiv(element->mapY * height, WorldMap::length);
            int dotX = jvm::idiv(width * element->mapX, WorldMap::width) + x;
            if (GlRenderer::enabled) {
                GlRaster::fillRectAlpha(dotX - 2, dotY + -2, 4, 4, 16776960, alpha);
            } else {
                SoftwareRaster::fillRectAlpha(dotX - 2, dotY + -2, 4, 4, 16776960, alpha);
            }
        }
    }
}

void Cs1ScriptRunner::startComponentDrag(int mouseY, int mouseX, jvm::Ref<Component> component) {
    if ((draggedComponent != nullptr) || isMenuOpen || ((component == nullptr) || (getDragParent(component) == nullptr))) {
        return;
    }
    draggedComponent = component;
    dragParentComponent = getDragParent(component);
    dragStartMouseX = mouseX;
    isDragging = false;
    dragElapsedTicks = 0;
    dragStartMouseY = mouseY;
}

jvm::Ref<Component> Cs1ScriptRunner::getDragParent(jvm::Ref<Component> component) {
    jvm::Ref<Component> parent = InterfaceList::getDragRenderParent(component);
    if (parent == nullptr) {
        parent = component->dragParent;
    }
    return parent;
}

void Cs1ScriptRunner::updateComponentDrag() {
    InterfaceList::redraw(draggedComponent);
    dragElapsedTicks++;
    if (InterfaceList::dragSourceFound && InterfaceList::dragParentFound) {
        int dragX = Mouse::lastMouseX;
        dragX -= dragStartMouseX;
        if (dragBoundsMinX > dragX) {
            dragX = dragBoundsMinX;
        }
        int dragY = Mouse::lastMouseY;
        if (dragBoundsMinX + dragParentComponent->width < dragX - -draggedComponent->width) {
            dragX = dragBoundsMinX + dragParentComponent->width - draggedComponent->width;
        }
        dragY -= dragStartMouseY;
        if (dragY < InterfaceList::dragParentY) {
            dragY = InterfaceList::dragParentY;
        }
        if (InterfaceList::dragParentY + dragParentComponent->height < dragY - -draggedComponent->height) {
            dragY = InterfaceList::dragParentY + dragParentComponent->height - draggedComponent->height;
        }
        int deltaY = dragY - InterfaceList::dragSourceY;
        int deltaX = dragX - InterfaceList::dragSourceX;
        int scrolledX = dragX + dragParentComponent->scrollX - dragBoundsMinX;
        int scrolledY = dragParentComponent->scrollY + dragY - InterfaceList::dragParentY;
        int deadzone = draggedComponent->dragDeadzone;
        if (dragElapsedTicks > draggedComponent->dragDeadtime && ((deadzone < deltaX) || (-deadzone > deltaX) || (deltaY > deadzone) || (deltaY < -deadzone))) {
            isDragging = true;
        }
        jvm::Ref<HookRequest> hookRequest;
        if (draggedComponent->onDragStart != nullptr && Cs1ScriptRunner::isDragging) {
            hookRequest = jvm::jnew<HookRequest>();
            hookRequest->source = draggedComponent;
            hookRequest->arguments = draggedComponent->onDragStart;
            hookRequest->mouseX = scrolledX;
            hookRequest->mouseY = scrolledY;
            ScriptRunner::run(hookRequest);
        }
        if (Mouse::pressedButton == 0) {
            if (isDragging) {
                if (draggedComponent->onDragRelease != nullptr) {
                    hookRequest = jvm::jnew<HookRequest>();
                    hookRequest->mouseY = scrolledY;
                    hookRequest->target = InterfaceList::dragTargetComponent;
                    hookRequest->mouseX = scrolledX;
                    hookRequest->arguments = draggedComponent->onDragRelease;
                    hookRequest->source = draggedComponent;
                    ScriptRunner::run(hookRequest);
                }
                if (InterfaceList::dragTargetComponent != nullptr && InterfaceList::getDragRenderParent(draggedComponent) != nullptr) {
                    Protocol::outboundBuffer->p1isaac(79);
                    Protocol::outboundBuffer->mp4(draggedComponent->id);
                    Protocol::outboundBuffer->ip2(InterfaceList::dragTargetComponent->createdComponentId);
                    Protocol::outboundBuffer->p4(InterfaceList::dragTargetComponent->id);
                    Protocol::outboundBuffer->ip2(draggedComponent->createdComponentId);
                }
            } else if (((VarpDomain::mouseButtons == 1) || MiniMenu::isComponentOptionAction(MiniMenu::size - 1)) && MiniMenu::size > 2) {
                ScriptRunner::layoutMiniMenu();
            } else if (MiniMenu::size > 0) {
                MiniMenu::processClick();
            }
            draggedComponent = nullptr;
        }
    } else if (dragElapsedTicks > 1) {
        draggedComponent = nullptr;
    }
}

// static initializers, in Java's textual order
void Cs1ScriptRunner::clinit() {
    CS1_PLACEHOLDER_1 = JagString::parse(jvm::String("(U1"));
    CS1_PLACEHOLDER_2 = JagString::parse(jvm::String("(U2"));
    CS1_PLACEHOLDER_3 = JagString::parse(jvm::String("(U3"));
    CS1_PLACEHOLDER_4 = JagString::parse(jvm::String("(U4"));
    CS1_PLACEHOLDER_5 = JagString::parse(jvm::String("(U5"));
    CS1_PLACEHOLDER_DNS = JagString::parse(jvm::String("(Udns"));
    CACHE_STAT_SEPARATOR = JagString::parse(jvm::String("(U (X"));
    CACHE_STAT_SUFFIX = JagString::parse(jvm::String("(U(Y"));
}

} // namespace rt4
