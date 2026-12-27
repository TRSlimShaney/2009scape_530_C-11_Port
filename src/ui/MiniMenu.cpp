#include "ui/MiniMenu.h"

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

// The sprites of the style, once they are loaded
Ref<Sprite> s_header, s_headerEdge, s_bottom, s_side, s_bottomEdge;

bool load(std::initializer_list<std::pair<Ref<Sprite>*, int>> sprites) {
    bool areLoaded = true, areReady = true;
    for (const auto& each : sprites) areLoaded = areLoaded && *each.first != nullptr;
    if (areLoaded) return true;
    for (const auto& each : sprites) areReady = areReady && Archives::all[Archives::SPRITES]->isFileReady(each.second);
    if (!areReady) return false;
    for (const auto& each : sprites) *each.first = Sprite::forRenderer(SpriteFile(Archives::all[Archives::SPRITES], each.second).softwareAlphaSprite());
    return true;
}

// The one that a click does: with a cheat on, Shift does the second one.
int topIndex() {
    const int size = MiniMenu::size();
    return Cheat::shiftClick && Keyboard::pressedKeys.at(Keyboard::KEY_SHIFT) && size > 2 ? size - 2 : size - 1;
}

bool isAt(int x, int y) { return InterfaceInput::mouseX == x && InterfaceInput::mouseY == y; }

void waitTo(MiniMenu::Waiting what) {
    MiniMenu::waiting = what;
    MiniMenu::waitingX = Mouse::clickX;
    MiniMenu::waitingY = Mouse::clickY;
}

// Whether the frame was drawn with the mouse where it clicked. If not, it waits for one that is.
bool isKnown(MiniMenu::Waiting what) {
    if (MiniMenu::waiting == what) {
        if (!isAt(MiniMenu::waitingX, MiniMenu::waitingY)) return false;
    } else if (!isAt(Mouse::clickX, Mouse::clickY)) {
        waitTo(what);
        return false;
    }
    MiniMenu::waiting = MiniMenu::NOTHING;
    return true;
}

void doTop() {
    if (!isKnown(MiniMenu::TO_CLICK)) return;
    const int top = topIndex();
    if (top >= 0) MenuActions::run(MiniMenu::entries[top]);
}

// An option that should not be done by accident: a click opens the menu.
bool isTopLater() { return MiniMenu::size() > 0 && MiniMenu::entries.back().action % MenuActions::LATER == MenuActions::LATER_OPTION; }

// Some users want that always.
bool opensOnClick() { return VarpDomain::mouseButtons == 1; }

int widthOfAll() {
    int width = Fonts::b12Full->getStringWidth(LocalizedText::of(Phrase::CHOOSE_OPTION));
    for (const MiniMenu::Entry& entry : MiniMenu::entries) width = std::max(width, Fonts::b12Full->getStringWidth(entry.text()));
    return width + 8;
}

int heightOfAll() { return MiniMenu::size() * LINE_HEIGHT + (MiniMenu::isStyled ? 26 : 22); }

void redrawBelow() { ScreenAreas::redraw(MiniMenu::x, MiniMenu::y, MiniMenu::width, MiniMenu::height); }

int lineY(int index) { return MiniMenu::y + MiniMenu::firstLineY() + (MiniMenu::size() - 1 - index) * LINE_HEIGHT; }

bool isIn(int index, int x, int y) {
    const int line = lineY(index);
    return x > MiniMenu::x && x < MiniMenu::x + MiniMenu::width && y > line - 13 && y < line + 3;
}

bool isUnderMouse(int index) { return isIn(index, Mouse::lastMouseX, Mouse::lastMouseY); }

// An item in an inventory is only taken by the click: it may be dragged.
bool takeItem() {
    const MiniMenu::Entry& top = MiniMenu::entries.back();
    if (!MenuActions::isOfItem(top.action)) return false;
    const Ref<Component> inventory = InterfaceList::getComponent(top.b);
    const ServerActiveProperties properties = InterfaceList::getServerActiveProperties(*inventory);
    if (!properties.isObjSwapEnabled() && !properties.isObjReplaceEnabled()) return false;
    HeldItem::take(inventory, top.a);
    return true;
}

void drawPlain() {
    const int x = MiniMenu::x, y = MiniMenu::y, width = MiniMenu::width, height = MiniMenu::height;
    const int BACKGROUND = 0x5D5447;
    Raster::fillRect(x, y, width, height, BACKGROUND);
    Raster::fillRect(x + 1, y + 1, width - 2, 16, 0);
    Raster::drawRect(x + 1, y + 18, width - 2, height - 19, 0);
    Fonts::b12Full->renderLeft(LocalizedText::of(Phrase::CHOOSE_OPTION), x + 3, y + 14, BACKGROUND, -1);
    for (int i = 0; i < MiniMenu::size(); i++) {
        Fonts::b12Full->renderLeft(MiniMenu::entries[i].text(), x + 3, lineY(i), isUnderMouse(i) ? 0xFFFF00 : 0xFFFFFF, 0);
    }
}

void drawAtSides(const Ref<Sprite>& sprite, int y) {
    sprite->render(MiniMenu::x, y);
    sprite->renderHorizontalFlip(MiniMenu::x + MiniMenu::width - sprite->width, y);
}

void drawAcross(const Ref<Sprite>& sprite, int y) {
    const int times = divide(MiniMenu::width, sprite->width);
    for (int i = 0; i < times; i++) sprite->render(MiniMenu::x + i * sprite->width, y);
}

void drawStyled() {
    const MiniMenu::Style& style = MiniMenu::style;
    const int x = MiniMenu::x, y = MiniMenu::y, width = MiniMenu::width, bottom = y + MiniMenu::height;
    const int HEADER = 20;
    if (load({{&s_header, style.headerSprite}, {&s_headerEdge, style.headerEdgeSprite}})) {
        drawAcross(s_header, y);
        drawAtSides(s_headerEdge, y);
    } else {
        Raster::fillRectAlpha(x, y, width, HEADER, style.color, 256 - style.transparency);
    }
    Fonts::b12Full->renderLeft(LocalizedText::of(Phrase::CHOOSE_OPTION), x + 3, y + 14, style.textColor, -1);
    Raster::fillRectAlpha(x, y + HEADER, width, MiniMenu::height - HEADER, style.color, 256 - style.transparency);
    for (int i = 0; i < MiniMenu::size(); i++) {
        if (isUnderMouse(i)) Raster::fillRectAlpha(x, lineY(i) - 13, width, 16, style.hoverColor, 256 - style.hoverTransparency);
    }
    if (load({{&s_bottom, style.bottomSprite}, {&s_side, style.sideSprite}, {&s_bottomEdge, style.bottomEdgeSprite}})) {
        drawAcross(s_bottom, bottom - s_bottom->height);
        const int times = divide(MiniMenu::height - HEADER, s_side->height);
        for (int i = 0; i < times; i++) drawAtSides(s_side, y + HEADER + i * s_side->height);
        drawAtSides(s_bottomEdge, bottom - s_bottomEdge->height);
    }
    for (int i = 0; i < MiniMenu::size(); i++) {
        Fonts::b12Full->renderLeft(MiniMenu::entries[i].text(), x + 3, lineY(i), isUnderMouse(i) ? style.hoverTextColor : style.textColor, 0);
    }
}

Text tooltipText() {
    const int size = MiniMenu::size();
    Text text;
    if (size < 2 && Selection::kind == Selection::ITEM) text = LocalizedText::of(Phrase::USE) + LocalizedText::of(Phrase::MINISEPARATOR) + Selection::itemName + " ->";
    else if (size < 2 && Selection::kind == Selection::COMPONENT) text = Selection::verb + LocalizedText::of(Phrase::MINISEPARATOR) + Selection::name + " ->";
    else text = MiniMenu::top().text();
    if (size > 2) text = text + "<col=ffffff> / " + Text::number(size - 2) + LocalizedText::of(Phrase::MOREOPTIONS);
    return text;
}

} // namespace

std::vector<MiniMenu::Entry> MiniMenu::entries;
bool MiniMenu::isOpen = false;
int MiniMenu::x = 0, MiniMenu::y = 0, MiniMenu::width = 0, MiniMenu::height = 0;
MiniMenu::Style MiniMenu::style{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
bool MiniMenu::isStyled = false;
int MiniMenu::defaultCursor = -1, MiniMenu::useCursor = -1, MiniMenu::examineCursor = -1;
Text MiniMenu::walkText;
int MiniMenu::tooltipSeed = 0;
Random MiniMenu::random;
const char* const MiniMenu::ITEM_COLOR = "<col=ff9040>";
MiniMenu::Waiting MiniMenu::waiting = NOTHING;
int MiniMenu::waitingX = 0, MiniMenu::waitingY = 0;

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
    if (size < MiniMenu::size()) entries.erase(entries.begin() + size, entries.end());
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

void MiniMenu::clearSprites() { s_header = s_headerEdge = s_bottom = s_side = s_bottomEdge = nullptr; }

int MiniMenu::firstLineY() { return isStyled ? 35 : 31; }

void MiniMenu::open() {
    if (!isKnown(TO_OPEN)) return;
    isOpen = true;
    width = widthOfAll();
    height = heightOfAll();
    x = std::max(std::min(InterfaceInput::mouseX - width / 2, GameShell::canvasWidth - width), 0);
    y = std::max(std::min(InterfaceInput::mouseY, GameShell::canvasHeight - (size() * LINE_HEIGHT + 21)), 0);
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
    if (HeldItem::inventory != nullptr || Dragging::component != nullptr) return;
    int button = Mouse::clickButton;
    if (!isOpen) {
        const bool isEmpty = size() == 0;
        if (button == 1 && !isEmpty && takeItem()) return;
        if (button == 1 && ((opensOnClick() && size() > 2) || isTopLater())) button = 2;
        if ((button == 2 && !isEmpty) || waiting == TO_OPEN) open();
        if ((button == 1 && !isEmpty) || waiting == TO_CLICK) doTop();
    } else if (button == 1) {
        for (int i = size() - 1; i >= 0; i--) {
            if (!isIn(i, Mouse::clickX, Mouse::clickY)) continue;
            MenuActions::run(entries[i]);
            break;
        }
        close();
    } else if (Mouse::lastMouseX < x - 10 || Mouse::lastMouseX > x + width + 10 || Mouse::lastMouseY < y - 10 || Mouse::lastMouseY > y + height + 10) {
        close();
    }
}

void MiniMenu::draw() {
    if (isStyled) drawStyled();
    else drawPlain();
    ScreenAreas::change(x, y, width, height);
}

void MiniMenu::drawTooltip(const Component* component, int left, int top) {
    if (size() < 2 && Selection::kind == Selection::NONE) return;
    const Text text = tooltipText();
    if (component == nullptr) {
        const int more = Fonts::b12Full->renderIrregular(text, left + 4, top + LINE_HEIGHT, random, tooltipSeed);
        ScreenAreas::redraw(left + 4, top, Fonts::b12Full->getStringWidth(text) + more, LINE_HEIGHT);
        return;
    }
    const Component& c = *component;
    Ref<Font> font = const_cast<Component*>(component)->getFont(Sprites::nameIcons);
    if (font == nullptr) font = Fonts::b12Full;
    UniqueArray<int> drawn(4);
    font->renderIrregular(text, left, top, c.width, c.height, c.color, c.shadowColor, c.halign, c.valign, random, tooltipSeed, drawn);
    ScreenAreas::redraw(drawn[0], drawn[1], drawn[2], drawn[3]);
}

} // namespace rt4
