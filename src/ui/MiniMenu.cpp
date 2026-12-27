#include "ui/MiniMenu.h"

#include "client/Client.h"
#include <algorithm>
#include <utility>

#include "cache/Js5.h"
#include "client/Archives.h"
#include "client/GameShell.h"
#include "config/ServerActiveProperties.h"
#include "config/VarpDomain.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/LocalizedText.h"
#include "core/Random.h"
#include "graphics/Font.h"
#include "graphics/Fonts.h"
#include "graphics/Raster.h"
#include "graphics/SoftwareSprite.h"
#include "graphics/Sprite.h"
#include "graphics/SpriteFile.h"
#include "graphics/Sprites.h"
#include "ui/Cheat.h"
#include "ui/Component.h"
#include "ui/Dragging.h"
#include "ui/HeldItem.h"
#include "ui/InterfaceList.h"
#include "ui/Keyboard.h"
#include "ui/MenuActions.h"
#include "ui/Mouse.h"
#include "ui/Selection.h"
#include "ui/InterfaceInput.h"
#include "ui/ScreenAreas.h"

namespace rt4 {

namespace {

const int MOST = 500;
const int LINE_HEIGHT = 15;

bool load(std::initializer_list<std::pair<Ref<Sprite>*, int>> sprites) {
    bool areLoaded = true, areReady = true;
    for (const auto& each : sprites) areLoaded = areLoaded && *each.first != nullptr;
    if (areLoaded) return true;
    for (const auto& each : sprites) areReady = areReady && theClient().archives.all[Archives::SPRITES]->isFileReady(each.second);
    if (!areReady) return false;
    for (const auto& each : sprites) *each.first = Sprite::forRenderer(SpriteFile(theClient().archives.all[Archives::SPRITES], each.second).softwareAlphaSprite());
    return true;
}

// The one that a click does: with a cheat on, Shift does the second one.
int topIndex() {
    const int size = theClient().miniMenu.size();
    return theClient().cheats.shiftClick && theClient().keyboard.pressedKeys.at(Keyboard::KEY_SHIFT) && size > 2 ? size - 2 : size - 1;
}

bool isAt(int x, int y) { return theClient().interfaceInput.mouseX == x && theClient().interfaceInput.mouseY == y; }

void waitTo(MiniMenu::Waiting what) {
    theClient().miniMenu.waiting = what;
    theClient().miniMenu.waitingX = theClient().mouse.clickX;
    theClient().miniMenu.waitingY = theClient().mouse.clickY;
}

// Whether the frame was drawn with the mouse where it clicked. If not, it waits for one that is.
bool isKnown(MiniMenu::Waiting what) {
    if (theClient().miniMenu.waiting == what) {
        if (!isAt(theClient().miniMenu.waitingX, theClient().miniMenu.waitingY)) return false;
    } else if (!isAt(theClient().mouse.clickX, theClient().mouse.clickY)) {
        waitTo(what);
        return false;
    }
    theClient().miniMenu.waiting = MiniMenu::NOTHING;
    return true;
}

void doTop() {
    if (!isKnown(MiniMenu::TO_CLICK)) return;
    const int top = topIndex();
    if (top >= 0) MenuActions::run(theClient().miniMenu.entries[top]);
}

// An option that should not be done by accident: a click opens the menu.
bool isTopLater() { return theClient().miniMenu.size() > 0 && theClient().miniMenu.entries.back().action % MenuActions::LATER == MenuActions::LATER_OPTION; }

// Some users want that always.
bool opensOnClick() { return theClient().varps.mouseButtons == 1; }

int widthOfAll() {
    int width = theClient().fonts.b12Full->getStringWidth(LocalizedText::of(Phrase::CHOOSE_OPTION));
    for (const MiniMenu::Entry& entry : theClient().miniMenu.entries) width = std::max(width, theClient().fonts.b12Full->getStringWidth(entry.text()));
    return width + 8;
}

int heightOfAll() { return theClient().miniMenu.size() * LINE_HEIGHT + (theClient().miniMenu.isStyled ? 26 : 22); }

void redrawBelow() { theClient().screenAreas.redraw(theClient().miniMenu.x, theClient().miniMenu.y, theClient().miniMenu.width, theClient().miniMenu.height); }

int lineY(int index) { return theClient().miniMenu.y + theClient().miniMenu.firstLineY() + (theClient().miniMenu.size() - 1 - index) * LINE_HEIGHT; }

bool isIn(int index, int x, int y) {
    const int line = lineY(index);
    return x > theClient().miniMenu.x && x < theClient().miniMenu.x + theClient().miniMenu.width && y > line - 13 && y < line + 3;
}

bool isUnderMouse(int index) { return isIn(index, theClient().mouse.lastMouseX, theClient().mouse.lastMouseY); }

// An item in an inventory is only taken by the click: it may be dragged.
bool takeItem() {
    const MiniMenu::Entry& top = theClient().miniMenu.entries.back();
    if (!MenuActions::isOfItem(top.action)) return false;
    const Ref<Component> inventory = theClient().interfaces.getComponent(top.b);
    const ServerActiveProperties properties = theClient().interfaces.getServerActiveProperties(*inventory);
    if (!properties.isObjSwapEnabled() && !properties.isObjReplaceEnabled()) return false;
    theClient().heldItem.take(inventory, top.a);
    return true;
}

void drawPlain() {
    const int x = theClient().miniMenu.x, y = theClient().miniMenu.y, width = theClient().miniMenu.width, height = theClient().miniMenu.height;
    const int BACKGROUND = 0x5D5447;
    Raster::fillRect(x, y, width, height, BACKGROUND);
    Raster::fillRect(x + 1, y + 1, width - 2, 16, 0);
    Raster::drawRect(x + 1, y + 18, width - 2, height - 19, 0);
    theClient().fonts.b12Full->renderLeft(LocalizedText::of(Phrase::CHOOSE_OPTION), x + 3, y + 14, BACKGROUND, -1);
    for (int i = 0; i < theClient().miniMenu.size(); i++) {
        theClient().fonts.b12Full->renderLeft(theClient().miniMenu.entries[i].text(), x + 3, lineY(i), isUnderMouse(i) ? 0xFFFF00 : 0xFFFFFF, 0);
    }
}

void drawAtSides(const Ref<Sprite>& sprite, int y) {
    sprite->render(theClient().miniMenu.x, y);
    sprite->renderHorizontalFlip(theClient().miniMenu.x + theClient().miniMenu.width - sprite->width, y);
}

void drawAcross(const Ref<Sprite>& sprite, int y) {
    const int times = divide(theClient().miniMenu.width, sprite->width);
    for (int i = 0; i < times; i++) sprite->render(theClient().miniMenu.x + i * sprite->width, y);
}

} // namespace

struct MiniMenu::Hidden {
    // The sprites of the style, once they are loaded
    Ref<Sprite> header, headerEdge, bottom, side, bottomEdge;
};

namespace {

typedef MiniMenu::Hidden Hidden;

void drawStyled(Hidden& my) {
    const MiniMenu::Style& style = theClient().miniMenu.style;
    const int x = theClient().miniMenu.x, y = theClient().miniMenu.y, width = theClient().miniMenu.width, bottom = y + theClient().miniMenu.height;
    const int HEADER = 20;
    if (load({{&my.header, style.headerSprite}, {&my.headerEdge, style.headerEdgeSprite}})) {
        drawAcross(my.header, y);
        drawAtSides(my.headerEdge, y);
    } else {
        Raster::fillRectAlpha(x, y, width, HEADER, style.color, 256 - style.transparency);
    }
    theClient().fonts.b12Full->renderLeft(LocalizedText::of(Phrase::CHOOSE_OPTION), x + 3, y + 14, style.textColor, -1);
    Raster::fillRectAlpha(x, y + HEADER, width, theClient().miniMenu.height - HEADER, style.color, 256 - style.transparency);
    for (int i = 0; i < theClient().miniMenu.size(); i++) {
        if (isUnderMouse(i)) Raster::fillRectAlpha(x, lineY(i) - 13, width, 16, style.hoverColor, 256 - style.hoverTransparency);
    }
    if (load({{&my.bottom, style.bottomSprite}, {&my.side, style.sideSprite}, {&my.bottomEdge, style.bottomEdgeSprite}})) {
        drawAcross(my.bottom, bottom - my.bottom->height);
        const int times = divide(theClient().miniMenu.height - HEADER, my.side->height);
        for (int i = 0; i < times; i++) drawAtSides(my.side, y + HEADER + i * my.side->height);
        drawAtSides(my.bottomEdge, bottom - my.bottomEdge->height);
    }
    for (int i = 0; i < theClient().miniMenu.size(); i++) {
        theClient().fonts.b12Full->renderLeft(theClient().miniMenu.entries[i].text(), x + 3, lineY(i), isUnderMouse(i) ? style.hoverTextColor : style.textColor, 0);
    }
}

Text tooltipText() {
    const int size = theClient().miniMenu.size();
    Text text;
    if (size < 2 && theClient().selection.kind == Selection::ITEM) text = LocalizedText::of(Phrase::USE) + LocalizedText::of(Phrase::MINISEPARATOR) + theClient().selection.itemName + " ->";
    else if (size < 2 && theClient().selection.kind == Selection::COMPONENT) text = theClient().selection.verb + LocalizedText::of(Phrase::MINISEPARATOR) + theClient().selection.name + " ->";
    else text = theClient().miniMenu.top().text();
    if (size > 2) text = text + "<col=ffffff> / " + Text::number(size - 2) + LocalizedText::of(Phrase::MOREOPTIONS);
    return text;
}

} // namespace

MiniMenu::MiniMenu() : hidden(new Hidden()) {}
MiniMenu::~MiniMenu() = default;

const char* const MiniMenu::ITEM_COLOR = "<col=ff9040>";

MiniMenu::Entry::Entry(const Text& op, const Text& name, int action, int64_t key, int a, int b, int cursor)
    : op(op), name(name), action(action), key(key), a(a), b(b), cursor(cursor) {}

Text MiniMenu::Entry::text() const {
    if (name == nullptr) return "";
    return name.length() > 0 ? op + LocalizedText::of(Phrase::MINISEPARATOR) + name : op;
}

const MiniMenu::Entry& MiniMenu::top() { return entries.at(topIndex()); }

void MiniMenu::add(const Entry& entry) {
    if (isOpen || size() >= MOST) return;
    entries.push_back(entry);
    if (entry.cursor == -1) entries.back().cursor = defaultCursor;
}

void MiniMenu::clear() {
    // The numbers of the first entry stay in it, as in the original. Cancel has no use for them.
    const Entry first = entries.empty() ? Entry("", "", 0, 0, 0, 0) : entries.front();
    entries.assign(1, Entry(LocalizedText::of(Phrase::CANCEL), "", MenuActions::CANCEL, first.key, first.a, first.b, defaultCursor));
}

void MiniMenu::truncate(int size) {
    if (size < theClient().miniMenu.size()) entries.erase(entries.begin() + size, entries.end());
}

void MiniMenu::sort() {
    std::stable_partition(entries.begin(), entries.end(), [](const Entry& entry) { return entry.action > 1000; });
}

void MiniMenu::removeInterfaces() {
    entries.erase(std::remove_if(entries.begin(), entries.end(), [](const Entry& entry) { return MenuActions::isOfInterface(entry.action); }), entries.end());
    redrawBelow();
    if (size() == 1) {
        isOpen = false;
    } else {
        width = widthOfAll();
        height = heightOfAll();
    }
}

void MiniMenu::clearSprites() { Hidden& my = *hidden; my.header = my.headerEdge = my.bottom = my.side = my.bottomEdge = nullptr; }

int MiniMenu::firstLineY() { return isStyled ? 35 : 31; }

void MiniMenu::open() {
    if (!isKnown(TO_OPEN)) return;
    isOpen = true;
    width = widthOfAll();
    height = heightOfAll();
    x = std::max(std::min(theClient().interfaceInput.mouseX - width / 2, theClient().canvasWidth - width), 0);
    y = std::max(std::min(theClient().interfaceInput.mouseY, theClient().canvasHeight - (size() * LINE_HEIGHT + 21)), 0);
}

void MiniMenu::close() {
    isOpen = false;
    redrawBelow();
}

void MiniMenu::click() {
    if ((opensOnClick() || isTopLater()) && size() > 2) open();
    else if (size() > 0) doTop();
}

void MiniMenu::handleClick() {
    if (theClient().heldItem.inventory != nullptr || theClient().dragging.component != nullptr) return;
    int button = theClient().mouse.clickButton;
    if (!isOpen) {
        const bool isEmpty = size() == 0;
        if (button == 1 && !isEmpty && takeItem()) return;
        if (button == 1 && ((opensOnClick() && size() > 2) || isTopLater())) button = 2;
        if ((button == 2 && !isEmpty) || waiting == TO_OPEN) open();
        if ((button == 1 && !isEmpty) || waiting == TO_CLICK) doTop();
    } else if (button == 1) {
        for (int i = size() - 1; i >= 0; i--) {
            if (!isIn(i, theClient().mouse.clickX, theClient().mouse.clickY)) continue;
            MenuActions::run(entries[i]);
            break;
        }
        close();
    } else if (theClient().mouse.lastMouseX < x - 10 || theClient().mouse.lastMouseX > x + width + 10 || theClient().mouse.lastMouseY < y - 10 || theClient().mouse.lastMouseY > y + height + 10) {
        close();
    }
}

void MiniMenu::draw() {
    Hidden& my = *hidden;
    if (isStyled) drawStyled(my);
    else drawPlain();
    theClient().screenAreas.change(x, y, width, height);
}

void MiniMenu::drawTooltip(const Component* component, int left, int top) {
    if (size() < 2 && theClient().selection.kind == Selection::NONE) return;
    const Text text = tooltipText();
    if (component == nullptr) {
        const int more = theClient().fonts.b12Full->renderIrregular(text, left + 4, top + LINE_HEIGHT, random, tooltipSeed);
        theClient().screenAreas.redraw(left + 4, top, theClient().fonts.b12Full->getStringWidth(text) + more, LINE_HEIGHT);
        return;
    }
    const Component& c = *component;
    Ref<Font> font = const_cast<Component*>(component)->getFont(theClient().sprites.nameIcons);
    if (font == nullptr) font = theClient().fonts.b12Full;
    UniqueArray<int> drawn(4);
    font->renderIrregular(text, left, top, c.width, c.height, c.color, c.shadowColor, c.halign, c.valign, random, tooltipSeed, drawn);
    theClient().screenAreas.redraw(drawn[0], drawn[1], drawn[2], drawn[3]);
}

} // namespace rt4
