#include "ui/NativeLayout.h"

#include <algorithm>

#include "client/Client.h"
#include "config/ConsoleProfile.h"
#include "gamepad/PadControls.h"
#include "platform/Gamepad.h"
#include "ui/Component.h"
#include "ui/InterfaceInput.h"
#include "ui/InterfaceLayout.h"
#include "ui/InterfaceList.h"
#include "ui/OpenInterfaces.h"
#include "graphics/Font.h"
#include "graphics/Model.h"
#include "graphics/SoftwareRaster.h"
#include "graphics/SoftwareSprite.h"
#include "graphics/Sprite.h"
#include "graphics/SpriteFile.h"
#include "ui/ComponentAssets.h"

namespace rt4 {

namespace {

// The interfaces, and the parts of the first
enum { TOP = 746, CHAT_BUTTONS = 751, CHAT = 752, CHAT_LINES = 137, PROGRESS = 371 };
enum { SCENE = 0, WINDOW = 6, MAP = 7, UNDER_MAP_FIRST = 17, UNDER_MAP_LAST = 19, BUTTONS = 23, TABS = 24, LAST_TAB = 69, CHAT_BOX = 70, PRIVATE = 71, OTHER_PRIVATE = 72, PANEL = 73, STATISTICS = 1, FIRST_POINTS = 13, MAP_BUTTON = 109, LOG_OUT = 12 };
const int TAB_LAYERS[] = {25, 40, 55};
// The title screen is made for 503 lines. The logo above the forms is smaller, and they are higher up.
enum { TITLE = 744, LOGO = 130, LOGO_WIDTH = 210, LOGO_HEIGHT = 72, HIGHER = 14 };
const int FORMS[] = {131, 132, 134};

const int WIDTH = ConsoleProfile::SD_OUTPUT_WIDTH, HEIGHT = ConsoleProfile::SD_OUTPUT_HEIGHT, INNER = WIDTH - 2 * NativeLayout::EDGE;
const int TWO_ROWS = 231, MAP_WIDTH = 220, MAP_BUTTON_SIZE = 43, TAB_ROW = 36, BUTTON_ROW = 23;  // the tabs as the game has them: two rows as wide as that
const int WIDE_CHAT = 519, HIGH_CHAT = 142, LOW_CHAT = 100;
// The chat's lines go from 12 to 480, a little less than in the game, and the scroll bar beside them ends at EDGE
const int CHAT_LEFT = 3, CHAT_WIDTH = WIDTH - CHAT_LEFT, NARROWER = WIDE_CHAT - CHAT_WIDTH, LINE_WIDTH = 484, SHORTER = 16, LOWER = HIGH_CHAT - LOW_CHAT;
// While it asks, its frame ends where the scene does. What is in it stays as wide as it is made for, in the frame's middle.
const int ASKING_WIDTH = WIDTH - 2 * NativeLayout::SCENE_EDGE, LESS_TO_ASK = WIDE_CHAT - ASKING_WIDTH;
const int WHOLE_QUESTIONS[] = {8, 10, 12};  // as wide as the frame: the game centers them
const int QUESTIONS[] = {3, 6, 9, 11};      // at places of their own

const int ABOVE_TABS = HEIGHT - NativeLayout::EDGE - TAB_ROW, ABOVE_BUTTONS = ABOVE_TABS - BUTTON_ROW;

int numberOf(const Component& c) { return c.id & 0xFFFF; }
bool isIn(const Component& c, int interface) { return c.id >> 16 == interface && c.childId == -1; }
bool isTabLayer(int number) { return std::find(std::begin(TAB_LAYERS), std::end(TAB_LAYERS), number) != std::end(TAB_LAYERS); }

bool isWholeQuestion(int number) { return std::find(std::begin(WHOLE_QUESTIONS), std::end(WHOLE_QUESTIONS), number) != std::end(WHOLE_QUESTIONS); }

bool isWindowOpen(Client& client) { return client.interfaces.openInterfaces.get(TOP << 16 | WINDOW) != nullptr; }

// The chat's frame is only there while it asks something or someone speaks, and that needs all of the room.
// The tutorial's texts only tell something, and would cover the buttons of a window.
bool isAsking(Client& client) {
    const int FRAME = 2, SPEECH = 12, TUTORIAL = 372;
    const OpenInterface* const speech = client.interfaces.openInterfaces.get(CHAT << 16 | SPEECH);
    if (speech != nullptr && speech->interfaceId == TUTORIAL && isWindowOpen(client)) return false;
    const Ref<Component> frame = client.interfaces.getComponent(CHAT << 16 | FRAME);
    return frame != nullptr && !frame->hidden;
}

// Without a controller there is no button to hold.
bool isMapWanted(Client& client) { return ConsoleProfile::hasMapAlways() || !platform::Gamepad::inUse() || client.padControls.wantsMap(); }

// As at the last update: all is placed for the same
bool s_wasAsking = false, s_hadWindow = false, s_hasMap = true;
bool hasCover() { return s_hadWindow || s_wasAsking; }  // where the panel would be
bool s_isPanelIn = false, s_wasInPanel = false;  // over that; and whether the pointer went there since

// Of the icons on the tabs, whose own pictures aren't in the middle of their stones: in one row that shows.
int tooFarRight(int number) {
    enum { SWORDS = 56, SKILLS = 57, ARMOR = 60, PRAYER = 61, CLAN = 66 };
    return number == SKILLS ? 2 : number == SWORDS || number == ARMOR || number == PRAYER || number == CLAN ? 1 : 0;
}

bool isForm(int number) { return std::find(std::begin(FORMS), std::end(FORMS), number) != std::end(FORMS); }

int panelLeft() { return WIDTH - NativeLayout::EDGE - 200; }

} // namespace

bool NativeLayout::hasLargeLogo = false;

void NativeLayout::setSize(Component& c) {
    const int number = numberOf(c);
    if (isIn(c, TOP)) {
        if (number == SCENE) {
            c.height = SCENE_HEIGHT;
        } else if (number == TABS || isTabLayer(number)) {
            c.width = 2 * TWO_ROWS;
            c.height = TAB_ROW;
        } else if (number == BUTTONS) {
            c.width = INNER;
        } else if (number == CHAT_BOX) {
            if (s_wasAsking) {
                c.width = ASKING_WIDTH;
                return;
            }
            c.width = CHAT_WIDTH;
            c.height = LOW_CHAT;
        }
    } else if (isIn(c, CHAT)) {
        if (s_wasAsking && isWholeQuestion(number)) c.width += LESS_TO_ASK;
    } else if (isIn(c, CHAT_BUTTONS)) {  // a little narrower each
        if (c.baseWidth == 56) c.width = 52;
        else if (c.baseWidth == 111) c.width = 105;
        else if (c.baseWidth == WIDE_CHAT) c.width = INNER;
    } else if (isIn(c, CHAT_LINES)) {
        const int LINES = 56, LINES_BAR = 57;
        if (c.baseWidth > 500) c.width -= NARROWER;
        if (c.baseWidth == LINE_WIDTH) c.width -= SHORTER;
        if (number == LINES || number == LINES_BAR) c.height -= LOWER;
    } else if (isIn(c, TITLE) && number == LOGO && !hasLargeLogo) {
        c.width = LOGO_WIDTH;
        c.height = LOGO_HEIGHT;
    }
}

void NativeLayout::setPlace(Component& c, int parentHeight) {
    const int number = numberOf(c);
    if (isIn(c, TOP)) {
        if (number > TABS && number <= LAST_TAB && !isTabLayer(number)) {  // the lower row comes to the right of the upper
            c.x = TWO_ROWS - c.width - c.baseX;
            c.y = 2 * TAB_ROW - c.height - c.baseY;
            c.x -= tooFarRight(number);
            if (c.y + c.height / 2 < TAB_ROW) return;
            c.x += TWO_ROWS;
            c.y -= TAB_ROW;
            return;
        }
        const bool makesRoom = number == MAP || (number >= UNDER_MAP_FIRST && number <= UNDER_MAP_LAST) || (number == CHAT_BOX && !s_wasAsking) || number == PRIVATE || number == OTHER_PRIVATE;
        if (!s_hasMap && ((number > MAP && number < UNDER_MAP_FIRST) || number == MAP_BUTTON || number == MAP_BUTTON + 1)) {
            const int column = number - FIRST_POINTS;  // without it the points are left, beside each other, and the buttons for the world map and to log out
            if (number == MAP_BUTTON || number == MAP_BUTTON + 1) {
                c.x = (MAP_WIDTH - 3 * 57 - c.width) / 2;
                c.y = (MAP_BUTTON_SIZE - c.height) / 2;
            } else if (number == LOG_OUT) {  // under that one: nothing else logs out
                c.x = (MAP_WIDTH - 3 * 57 - c.width) / 2;
                c.y = MAP_BUTTON_SIZE + 2;
            } else if (column < 0 || column > 3) {
                c.x = WIDTH;
            } else {
                c.x = MAP_WIDTH - (column < 3 ? 3 - column : 1) * c.width;
                c.y = column < 3 ? 4 : 4 + c.height;
            }
            return;
        }
        if ((s_hadWindow && makesRoom) || (number == PANEL && hasCover() && !s_isPanelIn)) {
            c.x = WIDTH;
            return;
        }
        switch (number) {
        case STATISTICS: case MAP: case UNDER_MAP_FIRST: case UNDER_MAP_FIRST + 1: case UNDER_MAP_LAST:
            c.x -= EDGE;
            c.y += EDGE;
            break;
        case WINDOW:
            c.x = (WIDTH - c.width) / 2;
            c.y = EDGE + (ABOVE_BUTTONS - EDGE - c.height) / 2;
            break;
        case BUTTONS:
            c.x = EDGE;
            c.y = ABOVE_BUTTONS;
            break;
        case TABS:
            c.x = (WIDTH - c.width) / 2;
            c.y = ABOVE_TABS;
            break;
        case CHAT_BOX:
            c.x = s_wasAsking ? (WIDTH - c.width) / 2 : +CHAT_LEFT;
            c.y = ABOVE_BUTTONS - c.height;
            break;
        case PRIVATE: case OTHER_PRIVATE:
            c.x = CHAT_LEFT + 9;
            c.y = ABOVE_BUTTONS - LOW_CHAT - c.height;
            break;
        case PANEL:
            c.x = panelLeft();
            c.y = ABOVE_TABS - c.height;
            break;
        }
        if (isTabLayer(number)) c.x = c.y = 0;
    } else if (isIn(c, CHAT)) {
        if (s_wasAsking && std::find(std::begin(QUESTIONS), std::end(QUESTIONS), number) != std::end(QUESTIONS)) c.x -= LESS_TO_ASK / 2;
    } else if (isIn(c, CHAT_BUTTONS)) {
        if (c.baseX >= 5) c.x = 2 + (c.baseX - 5) / 57 * 53;
    } else if (isIn(c, CHAT_LINES)) {
        const int TYPING = 50, LINES = 56, LINES_BAR = 57, LINE_ABOVE = 55;
        if (number == TYPING) c.y = parentHeight - c.height;
        if (number == LINES || number == LINES_BAR || number == LINE_ABOVE) c.y += LOWER;
        if (number == LINES_BAR) c.x -= SHORTER / 2;  // it is at the right of a frame that ends where the scene does
        if (c.baseX > 450) c.x -= NARROWER;
    } else if (isIn(c, TITLE)) {
        if (isForm(number)) c.y -= HIGHER;
        if (number != LOGO) return;
        c.x = (WIDTH - c.width) / 2;
        c.y = hasLargeLogo ? HEIGHT * 2 / 5 - c.height / 2 : EDGE + 2;
    } else if (isIn(c, PROGRESS)) {  // the tutorial's: it would be behind the tabs
        const int BAR = 25, BOTTOM = 332;
        if (number == BAR) c.y = s_hadWindow ? HEIGHT : ABOVE_BUTTONS - (s_wasAsking ? HIGH_CHAT : LOW_CHAT) - BOTTOM;
    }
}

void NativeLayout::update(Client& client) {
    if (!ConsoleProfile::isNative() || client.interfaces.topLevelInterface != TOP) return;
    const bool wasPanelIn = s_isPanelIn, hasWindow = isWindowOpen(client);
    const bool asks = isAsking(client), hasMap = isMapWanted(client);
    const int pointer = client.interfaceInput.mouseX;
    if (!hasWindow && !asks) s_isPanelIn = false;
    else if (!s_isPanelIn) s_isPanelIn = pointer >= WIDTH - 4;
    else if (pointer >= panelLeft()) s_wasInPanel = true;
    else if (s_wasInPanel) s_isPanelIn = false;
    if (!s_isPanelIn) s_wasInPanel = false;
    if (hasMap == s_hasMap && asks == s_wasAsking && hasWindow == s_hadWindow && s_isPanelIn == wasPanelIn) return;
    s_wasAsking = asks;
    s_hadWindow = hasWindow;
    s_hasMap = hasMap;
    InterfaceLayout::fitAll(client, true);
}

void NativeLayout::drawBackground(Client& client, int x, int y, int width) {
    const int BROWN = 897;  // what the game has behind some of its windows
    Ref<Sprite> tile = client.componentAssets.sprites.get(BROWN);  // kept as if a component had it, as some have
    if (tile == nullptr) {
        const Ref<SoftwareSprite> made = SpriteFile(client.interfaces.spriteProvider, BROWN).softwareSprite();
        if (made == nullptr) return client.raster.fillRect(x, y, width, COVERED, 0);  // isn't there yet
        tile = made->withPalette();
        client.componentAssets.sprites.put(tile, BROWN);
    }
    for (int down = 0; down < COVERED; down += tile->innerHeight) {
        for (int across = 0; across < width; across += tile->innerWidth) tile->render(client, x + across, y + down);
    }
    client.raster.fillRect(x, y, width, 1, 0x0F0D0A);  // and an edge
    client.raster.fillRect(x, y + 1, width, 1, 0x5D5040);
}

bool NativeLayout::hasMap() { return s_hasMap && !s_hadWindow; }
int NativeLayout::rightOfHints() { return WIDTH - EDGE - (s_hadWindow ? 0 : +MAP_WIDTH); }
int NativeLayout::bottomOfPoints() { return EDGE + (s_hadWindow ? 0 : +MAP_BUTTON_SIZE); }

bool NativeLayout::slideIn(Client& client) {
    if (!ConsoleProfile::isNative() || !hasCover() || s_isPanelIn) return false;
    s_isPanelIn = true;
    InterfaceLayout::fitAll(client, true);
    return true;
}

bool NativeLayout::isChatLine(const Component& c) { return isIn(c, CHAT_LINES) && c.baseWidth == LINE_WIDTH; }

bool NativeLayout::isOfChat(int interface) { return interface == CHAT_BUTTONS || interface == CHAT || interface == CHAT_LINES; }

} // namespace rt4
