#include "ui/ConsoleMenus.h"

#include <initializer_list>

#include "cache/Js5.h"
#include "client/Client.h"
#include "config/ConsoleProfile.h"
#include "net/ClientProt.h"
#include "ui/Component.h"
#include "ui/InterfaceList.h"

namespace rt4 {

namespace {

const int GRAPHICS = 742, TITLE = 744;               // the options in the game, and the title screen with its own
const int GRAPHICS_PARTS = 97, TITLE_PARTS = 434;  // of the cache's; SmaaMenu adds some

class Parts {
    Client& client_;
    const int interfaceId_;

public:
    Parts(Client& client, int interfaceId) : client_(client), interfaceId_(interfaceId) {}

    Ref<Component> get(int number) const {
        const Array<Ref<Component>>& all = client_.interfaces.components.at(interfaceId_);
        return number < all.length() ? all[number] : Ref<Component>();
    }
    void hide(std::initializer_list<int> numbers) const {
        for (const int number : numbers) if (const Ref<Component> part = get(number)) part->hidden = true;
    }
    void move(int first, int last, int down) const {
        for (int number = first; number <= last; number++) if (const Ref<Component> part = get(number)) part->baseY += down;
    }
};

void fitTitle(const Parts& parts) {
    enum { GRAPHICS_OPTIONS = 261, MUSIC_VOLUME = 263, QUIT = 264, SLIDER = 265, SLIDER_END = 272 };
    parts.hide({230, 231, QUIT});  // standard and high detail
    parts.move(GRAPHICS_OPTIONS, MUSIC_VOLUME, -16);
    parts.move(SLIDER, SLIDER_END, -16);

    // The graphics options: the kinds of display and the list of sizes; then the columns, which are placed from the bottom
    parts.hide({3, 139, 140, 141, 142, 143, 275, 276, 277, 278, 280, 281, 282, 283});
    for (const int column : {4, 29, 51, 73, 95}) parts.move(column, column, ConsoleProfile::isSd() ? 110 : 90);
    if (!ConsoleProfile::isSd()) return;
    enum { IDLE_ANIMATIONS = 20, SECOND_COLUMN = 29 };
    parts.hide({12, 37, 45, 59, 81, 103, TITLE_PARTS});  // lighting, water, flickering, fog, anti-aliasing, scenery shadows, SMAA
    if (parts.get(IDLE_ANIMATIONS) != nullptr) parts.get(IDLE_ANIMATIONS)->layer = TITLE << 16 | SECOND_COLUMN;  // beside the other two of its row
}

void fitGraphics(const Parts& parts) {
    enum { HEADING = 38, FIRST = 39, LAST = 91, BRIGHTNESS = 96, UP = 80, ROW = 17 };
    parts.hide({16, 26, 29, 30, 31, 37, 92});  // the kinds of display and the list of sizes
    parts.move(HEADING, LAST, -UP);
    parts.move(BRIGHTNESS, GRAPHICS_PARTS + 3, -UP);
    if (!ConsoleProfile::isSd() || ConsoleProfile::hasLargeView()) {
        // The visible levels and the ground's textures, which have one choice in a resizable window. Those below them move up.
        parts.hide({40, 89, 46, 71});
        parts.move(41, 45, -ROW);
        parts.move(74, 88, -ROW);
        parts.move(47, 70, -ROW);
        parts.move(GRAPHICS_PARTS, GRAPHICS_PARTS + 3, -ROW);
    }
    // Labels and buttons: flickering, scenery shadows, lighting, water, fog, anti-aliasing, SMAA
    if (ConsoleProfile::isSd()) parts.hide({45, 74, 48, 65, 49, 62, 50, 59, 51, 56, 52, 53, GRAPHICS_PARTS, GRAPHICS_PARTS + 1});
}

} // namespace

void ConsoleMenus::logOut(Client& client) {
    enum { LEAVING = 182, BUTTON = 205 };  // the interface that asks for it, and the kind of its button
    client.interfaces.checkId(LEAVING);
    if (!client.interfaces.load(LEAVING)) return;
    for (const Ref<Component>& part : client.interfaces.components.at(LEAVING)) {
        if (part == nullptr || part->clientCode != BUTTON || !ClientProt::isForServer(client, *part)) continue;
        ClientProt::sendPlainClick(client, *part);
        return;
    }
}

void ConsoleMenus::fit(Client& client, int interfaceId) {
    enum { LARGE_VIEW = 746, LOG_OUT = 12 };
    if (ConsoleProfile::isOn() && interfaceId == LARGE_VIEW) {
        const Ref<Component> button = Parts(client, interfaceId).get(LOG_OUT);
        if (button != nullptr) button->layer = button->id;  // in none that is drawn: a script would show it again if it were hidden
    }
    if (!ConsoleProfile::isOn() || (interfaceId != GRAPHICS && interfaceId != TITLE)) return;
    // Another cache may have other ones
    if (client.interfaces.interfaceProvider->getGroupCapacity(interfaceId) != (interfaceId == TITLE ? TITLE_PARTS : GRAPHICS_PARTS)) return;
    if (interfaceId == TITLE) fitTitle(Parts(client, interfaceId));
    else fitGraphics(Parts(client, interfaceId));
}

} // namespace rt4
