#include "ui/WorldMapMarkers.h"

#include <algorithm>
#include <cstdlib>

#include "client/Client.h"
#include "config/VarcDomain.h"
#include "core/Object.h"
#include "ui/Component.h"
#include "ui/InterfaceList.h"
#include "ui/WorldMap.h"
#include "world/Camera.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/SmoothMotion.h"

namespace rt4 {

namespace {

enum { INTERFACE = 755, MARKED_AREA = INTERFACE << 16 | 5, FIRST = INTERFACE << 16 | 6, COUNT = 5 };  // the first is the user's own
enum { FIRST_TILE = 623 };     // the client variable with the tile of the second. Each has two
enum { RINGS = 2, BOX = 2 };   // of a marker's parts: the first two are around the place, those after them are the box with the text

// The middle of the tile, in the world
bool tileOf(Client& client, int marker, double& x, double& y) {
    if (marker == 0) {
        const Ref<Player>& self = client.players.self;
        if (self == nullptr) return false;
        x = client.camera.originX + self->xFine / 128.0;
        y = client.camera.originY + self->yFine / 128.0;
        return true;
    }
    const int variable = FIRST_TILE + (marker - 1) * 2;
    if (variable >= client.varcs.varcs.length()) return false;
    const int tile = client.varcs.varcs.at(variable);
    if (tile == -1) return false;
    x = ((tile >> 14) & 0x3FFF) + 0.5;
    y = (tile & 0x3FFF) + 0.5;
    return true;
}

// The script moves the box aside where it would go over the edge. There it has to stand still while the place goes on.
bool isBoxAside(const Component& marker) {
    if (marker.children == nullptr || marker.children.length() <= BOX) return false;
    const Ref<Component>& box = marker.children.at(BOX);
    return box != nullptr && box->baseX != 0;
}

WorldMapMarkers::Shift shiftOfMarker(Client& client, const Component& marker) {
    const WorldMapMarkers::Shift none = {0, 0};
    const Ref<Component> area = client.interfaces.getComponent(MARKED_AREA);
    const Ref<Component>& map = client.worldMap.component;
    double tileX, tileY;
    if (area == nullptr || map == nullptr || map->layer != area->layer || !tileOf(client, marker.id - FIRST, tileX, tileY)) return none;
    const int width = area->width, height = area->height;
    // At the edge it is an arrow to a place that isn't shown.
    if (std::abs(marker.baseX) >= width / 2 || std::abs(marker.baseY) >= height / 2) return none;
    int x, y;  // on the map, then in the area
    if (!client.worldMap.placeOf(tileX, tileY, x, y)) return none;
    x = std::min(std::max(x + map->x - area->x, 0), width);
    y = std::min(std::max(y + map->y - area->y, 0), height);
    return WorldMapMarkers::Shift{x - (marker.x + marker.width / 2), y - (marker.y + marker.height / 2)};
}

} // namespace

WorldMapMarkers::Shift WorldMapMarkers::shiftOf(Client& client, const Component& component) {
    const int index = component.id - FIRST;
    if (index < 0 || index >= COUNT || !client.smoothMotion.isOn()) return Shift{0, 0};
    if (component.childId == -1) {
        Shift shift = shiftOfMarker(client, component);
        if (isBoxAside(component)) shift.x = 0;
        return shift;
    }
    if (component.childId >= RINGS) return Shift{0, 0};
    const Ref<Component> marker = client.interfaces.getComponent(component.id);
    if (marker == nullptr || !isBoxAside(*marker)) return Shift{0, 0};
    return Shift{shiftOfMarker(client, *marker).x, 0};
}

} // namespace rt4
