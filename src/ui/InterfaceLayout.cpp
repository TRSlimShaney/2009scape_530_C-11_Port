#include "ui/InterfaceLayout.h"

#include "client/Client.h"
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
bool isTested(const Component& c) { return theClient().cheats.qaOpTest && (theClient().interfaces.getServerActiveProperties(c).events != 0 || c.type == Component::LAYER); }

void setSize(Component& c, int parentWidth, int parentHeight) {
    enum { OF_CELLS = 3, OF_OTHER_SIDE = 4 };
    c.width = lengthOf(c.widthMode, c.baseWidth, parentWidth, c.width);
    c.height = lengthOf(c.heightMode, c.baseHeight, parentHeight, c.height);
    if (c.type == Component::INVENTORY || c.type == Component::INVENTORY_AS_TEXT) {
        const bool isText = c.type == Component::INVENTORY_AS_TEXT;
        if (c.widthMode == OF_CELLS) c.width = lengthOfCells(c.baseWidth, isText ? 115 : 32, c.invMarginX);
        if (c.heightMode == OF_CELLS) c.height = lengthOfCells(c.baseHeight, isText ? 12 : 32, c.invMarginY);
    }
    if (c.widthMode == OF_OTHER_SIDE) c.width = divide(c.aspectWidth * c.height, c.aspectHeight);
    if (c.heightMode == OF_OTHER_SIDE) c.height = divide(c.aspectHeight * c.width, c.aspectWidth);
    if (!isTested(c)) return;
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

void setPlace(Component& c, int parentWidth, int parentHeight) {
    c.x = placeOf(c.xMode, c.baseX, parentWidth, c.width);
    c.y = placeOf(c.yMode, c.baseY, parentHeight, c.height);
    if (!isTested(c)) return;
    c.x = keepWithin(c.x, c.width, parentWidth);
    c.y = keepWithin(c.y, c.height, parentHeight);
}

void fitIn(Component& c, int parentWidth, int parentHeight, bool runsScripts) {
    const int widthBefore = c.width, heightBefore = c.height;
    setSize(c, parentWidth, parentHeight);
    if (c.clientCode == Component::GAME) theClient().interfaces.gameViewportComponent = &c;
    if (runsScripts && c.onResize != nullptr && (c.width != widthBefore || c.height != heightBefore)) theClient().interfaceInput.addScript(&c, c.onResize);
    setPlace(c, parentWidth, parentHeight);
}

void fitLayer(const Array<Ref<Component>>& components, int layer, int width, int height, bool runsScripts) {
    for (const Ref<Component>& component : components) {
        if (component == nullptr || component->layer != layer) continue;
        Component& c = *component;
        fitIn(c, width, height, runsScripts);
        c.scrollX = std::max(std::min(c.scrollX, c.contentWidth - c.width), 0);
        c.scrollY = std::max(std::min(c.scrollY, c.contentHeight - c.height), 0);
        if (c.type == Component::LAYER) InterfaceLayout::fitContents(c, runsScripts);
    }
}

void fitInterface(int id, int width, int height, bool runsScripts) {
    if (theClient().interfaces.load(id)) fitLayer(theClient().interfaces.components.at(id), NO_LAYER, width, height, runsScripts);
}

} // namespace

void InterfaceLayout::fitAll(bool runsScripts) { fitInterface(theClient().interfaces.topLevelInterface, theClient().canvasWidth, theClient().canvasHeight, runsScripts); }

void InterfaceLayout::fitContents(const Component& layer, bool runsScripts) {
    const int width = layer.contentWidth == 0 ? layer.width : layer.contentWidth;
    const int height = layer.contentHeight == 0 ? layer.height : layer.contentHeight;
    fitLayer(theClient().interfaces.components.at(layer.id >> 16), layer.id, width, height, runsScripts);
    if (layer.children != nullptr) fitLayer(layer.children, layer.id, width, height, runsScripts);
    const OpenInterface* const opened = theClient().interfaces.openInterfaces.get(layer.id);
    if (opened != nullptr) fitInterface(opened->interfaceId, width, height, runsScripts);
}

void InterfaceLayout::fit(Component& component) {
    const Ref<Component> parent = theClient().interfaces.getParent(component);
    if (parent != nullptr) fitIn(component, parent->width, parent->height, false);
    else fitIn(component, theClient().canvasWidth, theClient().canvasHeight, false);
}

} // namespace rt4
