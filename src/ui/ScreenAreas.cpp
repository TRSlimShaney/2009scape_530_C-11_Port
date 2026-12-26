#include "ui/ScreenAreas.h"

#include <algorithm>

#include "client/Client.h"

namespace rt4 {

namespace {

bool isTouched(const ScreenAreas::Area& area, int x, int y, int width, int height) {
    return x < area.x + area.width && x + width > area.x && y < area.y + area.height && y + height > area.y;
}

} // namespace

const int ScreenAreas::MOST;
ScreenAreas::Area ScreenAreas::all[MOST];
int ScreenAreas::count = 0;
int ScreenAreas::cycle = -2;

void ScreenAreas::beginFrame() {
    cycle = Client::cycle;
    for (int i = 0; i < count; i++) {
        Area& area = all[i];
        area.isChanged = area.isChanged || area.isStale;
        area.isDrawn = area.isStale;
        area.isStale = false;
    }
}

int ScreenAreas::add(int x, int y, int width, int height) {
    if (count == MOST) {
        // the last one is stretched over what there is no room for
        Area& last = all[MOST - 1];
        const int right = std::max(last.x + last.width, x + width), bottom = std::max(last.y + last.height, y + height);
        last.x = std::min(last.x, x);
        last.y = std::min(last.y, y);
        last.width = right - last.x;
        last.height = bottom - last.y;
        return MOST - 1;
    }
    Area& area = all[count];
    area.x = x;
    area.y = y;
    area.width = width;
    area.height = height;
    return count++;
}

void ScreenAreas::redraw(int x, int y, int width, int height) {
    for (int i = 0; i < count; i++) {
        if (isTouched(all[i], x, y, width, height)) all[i].isStale = true;
    }
}

void ScreenAreas::redrawAll() {
    for (Area& area : all) area.isStale = true;
}

void ScreenAreas::change(int x, int y, int width, int height) {
    for (int i = 0; i < count; i++) {
        if (isTouched(all[i], x, y, width, height)) all[i].isChanged = true;
    }
}

void ScreenAreas::changeAll() {
    for (Area& area : all) area.isChanged = true;
}

void ScreenAreas::showAll() {
    for (int i = 0; i < count; i++) all[i].isChanged = false;
}

} // namespace rt4
