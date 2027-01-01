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
#include "platform/Gamepad.h"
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
#include "config/ConsoleProfile.h"
#include "ui/NativeLayout.h"

namespace rt4 {

namespace {

const int MOST = 500;
const int LINE_HEIGHT = 15;

bool load(Client& client, std::initializer_list<std::pair<Ref<Sprite>*, int>> sprites) {
    bool areLoaded = true, areReady = true;
    for (const auto& each : sprites) areLoaded = areLoaded && *each.first != nullptr;
    if (areLoaded) return true;
    for (const auto& each : sprites) areReady = areReady && client.archives.all[Archives::SPRITES]->isFileReady(each.second);
    if (!areReady) return false;
    for (const auto& each : sprites) *each.first = Sprite::forRenderer(client, SpriteFile(client.archives.all[Archives::SPRITES], each.second).softwareAlphaSprite());
    return std::all_of(sprites.begin(), sprites.end(), [](const std::pair<Ref<Sprite>*, int>& each) { return *each.first != nullptr; });  // or they are damaged
}

// The one that a click does: with a cheat on, Shift does the second one.
int topIndex(Client& client) {
    const int size = client.miniMenu.size();
    return client.cheats.shiftClick && client.keyboard.pressedKeys.at(Keyboard::KEY_SHIFT) && size > 2 ? size - 2 : size - 1;
}

bool isAt(Client& client, int x, int y) { return client.interfaceInput.mouseX == x && client.interfaceInput.mouseY == y; }

void waitTo(Client& client, MiniMenu::Waiting what) {
    client.miniMenu.waiting = what;
    client.miniMenu.waitingX = client.mouse.clickX;
    client.miniMenu.waitingY = client.mouse.clickY;
}

// Whether the frame was drawn with the mouse where it clicked. If not, it waits for one that is.
bool isKnown(Client& client, MiniMenu::Waiting what) {
    if (client.miniMenu.waiting == what) {
        if (!isAt(client, client.miniMenu.waitingX, client.miniMenu.waitingY)) return false;
    } else if (!isAt(client, client.mouse.clickX, client.mouse.clickY)) {
        waitTo(client, what);
        return false;
    }
    client.miniMenu.waiting = MiniMenu::NOTHING;
    return true;
}

void doTop(Client& client) {
    if (!isKnown(client, MiniMenu::TO_CLICK)) return;
    const int top = topIndex(client);
    if (top >= 0) MenuActions::run(client, client.miniMenu.entries[top]);
}

// An option that should not be done by accident: a click opens the menu.
bool isTopLater(Client& client) { return client.miniMenu.size() > 0 && client.miniMenu.entries.back().action % MenuActions::LATER == MenuActions::LATER_OPTION; }

// Some users want that always, because their mouse has one button. A gamepad has another for the menu.
bool opensOnClick(Client& client) { return client.varps.mouseButtons == 1 && !platform::Gamepad::inUse(); }

int widthOfAll(Client& client) {
    int width = client.fonts.b12Full->getStringWidth(LocalizedText::of(Phrase::CHOOSE_OPTION));
    for (const MiniMenu::Entry& entry : client.miniMenu.entries) width = std::max(width, client.fonts.b12Full->getStringWidth(entry.text()));
    return width + 8;
}

int heightOfAll(Client& client) { return client.miniMenu.size() * LINE_HEIGHT + (client.miniMenu.isStyled ? 26 : 22); }

void redrawBelow(Client& client) { client.screenAreas.redraw(client.miniMenu.x, client.miniMenu.y, client.miniMenu.width, client.miniMenu.height); }

int lineY(Client& client, int index) { return client.miniMenu.y + client.miniMenu.firstLineY() + (client.miniMenu.size() - 1 - index) * LINE_HEIGHT; }

bool isIn(Client& client, int index, int x, int y) {
    const int line = lineY(client, index);
    return x > client.miniMenu.x && x < client.miniMenu.x + client.miniMenu.width && y > line - 13 && y < line + 3;
}

bool isUnderMouse(Client& client, int index) { return isIn(client, index, client.mouse.lastMouseX, client.mouse.lastMouseY); }

// An item in an inventory is only taken by the click: it may be dragged.
bool takeItem(Client& client) {
    const MiniMenu::Entry& top = client.miniMenu.entries.back();
    if (!MenuActions::isOfItem(top.action)) return false;
    const Ref<Component> inventory = client.interfaces.getComponent(top.b);
    const ServerActiveProperties properties = client.interfaces.getServerActiveProperties(*inventory);
    if (!properties.isObjSwapEnabled() && !properties.isObjReplaceEnabled()) return false;
    client.heldItem.take(inventory, top.a);
    return true;
}

void drawPlain(Client& client) {
    const int x = client.miniMenu.x, y = client.miniMenu.y, width = client.miniMenu.width, height = client.miniMenu.height;
    const int BACKGROUND = 0x5D5447;
    Raster::fillRect(client, x, y, width, height, BACKGROUND);
    Raster::fillRect(client, x + 1, y + 1, width - 2, 16, 0);
    Raster::drawRect(client, x + 1, y + 18, width - 2, height - 19, 0);
    client.fonts.b12Full->renderLeft(client, LocalizedText::of(Phrase::CHOOSE_OPTION), x + 3, y + 14, BACKGROUND, -1);
    for (int i = 0; i < client.miniMenu.size(); i++) {
        client.fonts.b12Full->renderLeft(client, client.miniMenu.entries[i].text(), x + 3, lineY(client, i), isUnderMouse(client, i) ? 0xFFFF00 : 0xFFFFFF, 0);
    }
}

void drawAtSides(Client& client, const Ref<Sprite>& sprite, int y) {
    sprite->render(client, client.miniMenu.x, y);
    sprite->renderHorizontalFlip(client, client.miniMenu.x + client.miniMenu.width - sprite->width, y);
}

void drawAcross(Client& client, const Ref<Sprite>& sprite, int y) {
    const int times = divide(client.miniMenu.width, sprite->width);
    for (int i = 0; i < times; i++) sprite->render(client, client.miniMenu.x + i * sprite->width, y);
}

} // namespace

struct MiniMenu::Hidden {
    // The sprites of the style, once they are loaded
    Ref<Sprite> header, headerEdge, bottom, side, bottomEdge;
};

namespace {

typedef MiniMenu::Hidden Hidden;

void drawStyled(Client& client, Hidden& my) {
    const MiniMenu::Style& style = client.miniMenu.style;
    const int x = client.miniMenu.x, y = client.miniMenu.y, width = client.miniMenu.width, bottom = y + client.miniMenu.height;
    const int HEADER = 20;
    if (load(client, {{&my.header, style.headerSprite}, {&my.headerEdge, style.headerEdgeSprite}})) {
        drawAcross(client, my.header, y);
        drawAtSides(client, my.headerEdge, y);
    } else {
        Raster::fillRectAlpha(client, x, y, width, HEADER, style.color, 256 - style.transparency);
    }
    client.fonts.b12Full->renderLeft(client, LocalizedText::of(Phrase::CHOOSE_OPTION), x + 3, y + 14, style.textColor, -1);
    Raster::fillRectAlpha(client, x, y + HEADER, width, client.miniMenu.height - HEADER, style.color, 256 - style.transparency);
    for (int i = 0; i < client.miniMenu.size(); i++) {
        if (isUnderMouse(client, i)) Raster::fillRectAlpha(client, x, lineY(client, i) - 13, width, 16, style.hoverColor, 256 - style.hoverTransparency);
    }
    if (load(client, {{&my.bottom, style.bottomSprite}, {&my.side, style.sideSprite}, {&my.bottomEdge, style.bottomEdgeSprite}})) {
        drawAcross(client, my.bottom, bottom - my.bottom->height);
        const int times = divide(client.miniMenu.height - HEADER, my.side->height);
        for (int i = 0; i < times; i++) drawAtSides(client, my.side, y + HEADER + i * my.side->height);
        drawAtSides(client, my.bottomEdge, bottom - my.bottomEdge->height);
    }
    for (int i = 0; i < client.miniMenu.size(); i++) {
        client.fonts.b12Full->renderLeft(client, client.miniMenu.entries[i].text(), x + 3, lineY(client, i), isUnderMouse(client, i) ? style.hoverTextColor : style.textColor, 0);
    }
}

Text moreOptionsText(Client& client) { return Text::number(client.miniMenu.size() - 2) + LocalizedText::of(Phrase::MOREOPTIONS); }

Text tooltipText(Client& client, bool tellsMore = true) {
    const int size = client.miniMenu.size();
    Text text;
    if (size < 2 && client.selection.kind == Selection::ITEM) text = LocalizedText::of(Phrase::USE) + LocalizedText::of(Phrase::MINISEPARATOR) + client.selection.itemName + " ->";
    else if (size < 2 && client.selection.kind == Selection::COMPONENT) text = client.selection.verb + LocalizedText::of(Phrase::MINISEPARATOR) + client.selection.name + " ->";
    else text = client.miniMenu.top().text();
    if (size > 2 && tellsMore) text = text + "<col=ffffff> / " + moreOptionsText(client);
    return text;
}

// Not in the original: in lines that end before what is at the right. What more there is has a line of its own then.
std::vector<Text> tooltipLines(Client& client, int width) {
    const Font& font = *client.fonts.b12Full;
    const auto fits = [&](const Text& text) { return font.getStringWidth(text) + text.length() / 3 <= width; };  // with its random gaps
    const Text whole = tooltipText(client);
    if (fits(whole)) return {whole};
    const Text option = tooltipText(client, false);
    std::vector<Text> lines = {option};
    if (!fits(option)) lines = font.splitParagraph(option, width - option.length() / 3);
    std::string color;  // goes on in the next line
    for (Text& line : lines) {
        line = Text(color) + line;
        const std::string all = line.bytes();
        const size_t at = all.rfind("<col="), end = all.rfind("</col>");
        color = at == std::string::npos || (end != std::string::npos && end > at) ? std::string() : all.substr(at, all.find('>', at) + 1 - at);
    }
    if (client.miniMenu.size() > 2) lines.push_back(moreOptionsText(client));
    return lines;
}

} // namespace

MiniMenu::MiniMenu(Client& client) : client_(client), hidden(new Hidden()) {}
MiniMenu::~MiniMenu() = default;

const char* const MiniMenu::ITEM_COLOR = "<col=ff9040>";

MiniMenu::Entry::Entry(const Text& op, const Text& name, int action, int64_t key, int a, int b, int cursor)
    : op(op), name(name), action(action), key(key), a(a), b(b), cursor(cursor) {}

Text MiniMenu::Entry::text() const {
    if (name == nullptr) return "";
    return name.length() > 0 ? op + LocalizedText::of(Phrase::MINISEPARATOR) + name : op;
}

const MiniMenu::Entry& MiniMenu::top() { return entries.at(topIndex(client_)); }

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
    if (size < client_.miniMenu.size()) entries.erase(entries.begin() + size, entries.end());
}

void MiniMenu::sort() {
    std::stable_partition(entries.begin(), entries.end(), [](const Entry& entry) { return entry.action > 1000; });
}

void MiniMenu::removeInterfaces() {
    entries.erase(std::remove_if(entries.begin(), entries.end(), [](const Entry& entry) { return MenuActions::isOfInterface(entry.action); }), entries.end());
    redrawBelow(client_);
    if (size() == 1) {
        isOpen = false;
    } else {
        width = widthOfAll(client_);
        height = heightOfAll(client_);
    }
}

void MiniMenu::clearSprites() { Hidden& my = *hidden; my.header = my.headerEdge = my.bottom = my.side = my.bottomEdge = nullptr; }

int MiniMenu::firstLineY() { return isStyled ? 35 : 31; }

void MiniMenu::open() {
    if (!isKnown(client_, TO_OPEN)) return;
    isOpen = true;
    width = widthOfAll(client_);
    height = heightOfAll(client_);
    const int edge = ConsoleProfile::isNative() ? +NativeLayout::EDGE : 0;  // not in the original
    x = std::max(std::min(client_.interfaceInput.mouseX - width / 2, client_.canvasWidth - width - edge), edge);
    y = std::max(std::min(client_.interfaceInput.mouseY, client_.canvasHeight - (size() * LINE_HEIGHT + 21) - edge), edge);
}

void MiniMenu::close() {
    isOpen = false;
    redrawBelow(client_);
}

void MiniMenu::click() {
    if ((opensOnClick(client_) || isTopLater(client_)) && size() > 2) open();
    else if (size() > 0) doTop(client_);
}

void MiniMenu::handleClick() {
    if (client_.heldItem.inventory != nullptr || client_.dragging.component != nullptr) return;
    int button = client_.mouse.clickButton;
    if (!isOpen) {
        const bool isEmpty = size() == 0;
        if (button == 1 && !isEmpty && takeItem(client_)) return;
        if (button == 1 && ((opensOnClick(client_) && size() > 2) || isTopLater(client_))) button = 2;
        if ((button == 2 && !isEmpty) || waiting == TO_OPEN) open();
        if ((button == 1 && !isEmpty) || waiting == TO_CLICK) doTop(client_);
    } else if (button == 1) {
        for (int i = size() - 1; i >= 0; i--) {
            if (!isIn(client_, i, client_.mouse.clickX, client_.mouse.clickY)) continue;
            MenuActions::run(client_, entries[i]);
            break;
        }
        close();
    } else if (client_.mouse.lastMouseX < x - 10 || client_.mouse.lastMouseX > x + width + 10 || client_.mouse.lastMouseY < y - 10 || client_.mouse.lastMouseY > y + height + 10) {
        close();
    }
}

void MiniMenu::draw() {
    Hidden& my = *hidden;
    if (isStyled) drawStyled(client_, my);
    else drawPlain(client_);
    client_.screenAreas.change(x, y, width, height);
}

void MiniMenu::drawTooltip(const Component* component, int left, int top) {
    if (size() < 2 && client_.selection.kind == Selection::NONE) return;
    if (component == nullptr && ConsoleProfile::isNative()) {
        for (const Text& line : tooltipLines(client_, NativeLayout::rightOfHints() - left - 4)) {
            client_.fonts.b12Full->renderIrregular(client_, line, left + 4, top + LINE_HEIGHT, random, tooltipSeed);
            top += LINE_HEIGHT;
        }
        return;
    }
    const Text text = tooltipText(client_);
    if (component == nullptr) {
        const int more = client_.fonts.b12Full->renderIrregular(client_, text, left + 4, top + LINE_HEIGHT, random, tooltipSeed);
        client_.screenAreas.redraw(left + 4, top, client_.fonts.b12Full->getStringWidth(text) + more, LINE_HEIGHT);
        return;
    }
    const Component& c = *component;
    Ref<Font> font = const_cast<Component*>(component)->getFont(client_, client_.sprites.nameIcons);
    if (font == nullptr) font = client_.fonts.b12Full;
    UniqueArray<int> drawn(4);
    font->renderIrregular(client_, text, left, top, c.width, c.height, c.color, c.look->shadowColor, c.halign, c.valign, random, tooltipSeed, drawn);
    client_.screenAreas.redraw(drawn[0], drawn[1], drawn[2], drawn[3]);
}

} // namespace rt4
