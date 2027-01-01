#include "ui/InterfaceLayout.h"

#include "client/Client.h"
#include "config/ConsoleProfile.h"
#include <algorithm>

#include "client/GameShell.h"
#include "config/ServerActiveProperties.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "ui/Cheat.h"
#include "ui/Component.h"
#include "ui/OpenInterfaces.h"
#include "ui/InterfaceInput.h"
#include "ui/InterfaceList.h"
#include "ui/LayerParts.h"
#include "ui/NativeLayout.h"

namespace rt4 {

namespace {

const int NO_LAYER = -1;

int partOf(int whole, int part) { return part * whole >> 14; }

int lengthOf(int mode, int base, int parent, int current) {
    enum { FIXED, LESS, PART };
    switch (mode) {
    case FIXED: return base;
    case LESS: return parent - base;
    case PART: return partOf(parent, base);
    default: return current;
    }
}

int placeOf(int mode, int base, int parent, int length) {
    enum { FROM_START, FROM_MIDDLE, FROM_END, PART_FROM_START, PART_FROM_MIDDLE };
    switch (mode) {
    case FROM_START: return base;
    case FROM_MIDDLE: return (parent - length) / 2 + base;
    case FROM_END: return parent - length - base;
    case PART_FROM_START: return partOf(parent, base);
    case PART_FROM_MIDDLE: return partOf(parent, base) + (parent - length) / 2;
    default: return parent - partOf(parent, base) - length;
    }
}

int lengthOfCells(int count, int each, int margin) { return count * each + (count - 1) * margin; }

// With a cheat, all that does something is to be seen.
bool isTested(Client& client, const Component& c) { return client.cheats.qaOpTest && (client.interfaces.getServerActiveProperties(c).events != 0 || c.type == Component::LAYER); }

void setSize(Client& client, Component& c, int parentWidth, int parentHeight) {
    enum { OF_CELLS = 3, OF_OTHER_SIDE = 4 };
    c.width = lengthOf(c.widthMode, c.baseWidth, parentWidth, c.width);
    c.height = lengthOf(c.heightMode, c.baseHeight, parentHeight, c.height);
    if (c.type == Component::INVENTORY || c.type == Component::INVENTORY_AS_TEXT) {
        const bool isText = c.type == Component::INVENTORY_AS_TEXT;
        if (c.widthMode == OF_CELLS) c.width = lengthOfCells(c.baseWidth, isText ? 115 : 32, c.items->marginX);
        if (c.heightMode == OF_CELLS) c.height = lengthOfCells(c.baseHeight, isText ? 12 : 32, c.items->marginY);
    }
    if (c.widthMode == OF_OTHER_SIDE) c.width = divide(c.look->aspectWidth * c.height, c.look->aspectHeight);
    if (c.heightMode == OF_OTHER_SIDE) c.height = divide(c.look->aspectHeight * c.width, c.look->aspectWidth);
    if (!isTested(client, c)) return;
    if (c.height < 5 && c.width < 5) {
        c.height = c.width = 5;
    } else {
        if (c.width <= 0) c.width = 5;
        if (c.height <= 0) c.height = 5;
    }
}

int keepWithin(int place, int length, int parent) {
    if (place < 0) return 0;
    return place + length > parent ? parent - length : place;
}

void setPlace(Client& client, Component& c, int parentWidth, int parentHeight) {
    c.x = placeOf(c.xMode, c.baseX, parentWidth, c.width);
    c.y = placeOf(c.yMode, c.baseY, parentHeight, c.height);
    // Not in the original: on a wider picture (ConsoleProfile::isWide) the login screen's torches are not at its edges, but as far
    // from its middle as ever.
    if (c.clientCode == Component::FLAMES && client.canvasWidth > ConsoleProfile::SD_WIDTH) {
        const int wider = client.canvasWidth - ConsoleProfile::SD_WIDTH, left = wider / 2;
        c.x += c.x + c.width / 2 < parentWidth / 2 ? left : left - wider;
    }
    if (!isTested(client, c)) return;
    c.x = keepWithin(c.x, c.width, parentWidth);
    c.y = keepWithin(c.y, c.height, parentHeight);
}

void fitIn(Client& client, Component& c, int parentWidth, int parentHeight, bool runsScripts) {
    const int widthBefore = c.width, heightBefore = c.height;
    const bool isNative = ConsoleProfile::isNative();  // not in the original
    setSize(client, c, parentWidth, parentHeight);
    if (isNative) NativeLayout::setSize(c);
    if (c.clientCode == Component::GAME) client.interfaces.gameViewportComponent = &c;
    if (runsScripts && c.scripts.has(ScriptCalls::RESIZE) && (c.width != widthBefore || c.height != heightBefore)) client.interfaceInput.addScript(&c, c.scripts.get(ScriptCalls::RESIZE));
    setPlace(client, c, parentWidth, parentHeight);
    if (isNative) NativeLayout::setPlace(c, parentHeight);
}

void fitLayer(Client& client, const Array<Ref<Component>>& components, int layer, int width, int height, bool runsScripts) {
    const LayerParts parts(components, layer);
    for (int i = parts.first(); i != -1; i = parts.after(i)) {
        const Ref<Component> component = components.at(i);
        Component& c = *component;
        fitIn(client, c, width, height, runsScripts);
        c.scrollX = std::max(std::min(c.scrollX, c.contentWidth - c.width), 0);
        c.scrollY = std::max(std::min(c.scrollY, c.contentHeight - c.height), 0);
        if (c.type == Component::LAYER) InterfaceLayout::fitContents(client, c, runsScripts);
    }
}

void fitInterface(Client& client, int id, int width, int height, bool runsScripts) {
    if (client.interfaces.load(id)) fitLayer(client, client.interfaces.components.at(id), NO_LAYER, width, height, runsScripts);
}

} // namespace

void InterfaceLayout::fitAll(Client& client, bool runsScripts) { fitInterface(client, client.interfaces.topLevelInterface, client.canvasWidth, client.canvasHeight, runsScripts); }

void InterfaceLayout::fitContents(Client& client, const Component& layer, bool runsScripts) {
    const int width = layer.contentWidth == 0 ? layer.width : layer.contentWidth;
    const int height = layer.contentHeight == 0 ? layer.height : layer.contentHeight;
    fitLayer(client, client.interfaces.components.at(layer.id >> 16), layer.id, width, height, runsScripts);
    if (layer.children != nullptr) fitLayer(client, layer.children, layer.id, width, height, runsScripts);
    const OpenInterface* const opened = client.interfaces.openInterfaces.get(layer.id);
    if (opened != nullptr) fitInterface(client, opened->interfaceId, width, height, runsScripts);
}

void InterfaceLayout::fit(Client& client, Component& component) {
    const Ref<Component> parent = client.interfaces.getParent(component);
    if (parent != nullptr) fitIn(client, component, parent->width, parent->height, false);
    else fitIn(client, component, client.canvasWidth, client.canvasHeight, false);
}

} // namespace rt4
