// See PadSky.h.
#include "gamepad/PadSky.h"

#include "client/Client.h"
#include <algorithm>
#include <cmath>
#include "platform/Gamepad.h"
#include "core/Text.h"
#include "gamepad/PadControls.h"
#include "gamepad/PadWalk.h"
#include "gamepad/PadDraw.h"
#include "gamepad/PadSettings.h"
#include "gamepad/PadTargets.h"
#include "world/Camera.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/User.h"

namespace rt4 {

namespace {

using platform::Gamepad;

const double PI = 3.14159265358979;
const double FASTEST = 11.0, NEAR_SPEED = 0.45;  // tiles a second, and its part over something to use
const double SETTLE = 7.0;                       // of the way left, a second
const int FURTHEST = 15;                         // tiles from the player: the server tells of no one further off

double originX() { return theClient().camera.originX * 128.0; }
double originY() { return theClient().camera.originY * 128.0; }

} // namespace

bool PadSky::on() { return theClient().padSettings.now().sky && theClient().padControls.playing(); }

struct PadSky::Hidden {
    bool away = false, going = false;
    double x = 0.0, y = 0.0;        // in fine units, on the whole world's map: the loaded part of it changes
    double toX = 0.0, toY = 0.0;    // while going
    int playerX = 0, playerY = 0;  // tiles
    int plane = -1;
    double time = 0.0;
};

namespace {

typedef PadSky::Hidden Hidden;

} // namespace

PadSky::PadSky() : hidden(new Hidden()) {}
PadSky::~PadSky() = default;

bool PadSky::away() { Hidden& my = *hidden; return my.away && on(); }

void PadSky::toggle() {
    Hidden& my = *hidden;
    theClient().padSettings.now().sky = !theClient().padSettings.now().sky;
    theClient().padSettings.save();
    my.away = false;
}

void PadSky::comeBack() { Hidden& my = *hidden; my.away = my.going = false; }

int PadSky::x() { Hidden& my = *hidden; return away() ? (int)(my.x - originX()) : theClient().players.self->xFine; }

int PadSky::y() { Hidden& my = *hidden; return away() ? (int)(my.y - originY()) : theClient().players.self->yFine; }

void PadSky::moveTo(int xFine, int yFine) {
    Hidden& my = *hidden;
    if (!my.away) {
        my.x = originX() + theClient().players.self->xFine;
        my.y = originY() + theClient().players.self->yFine;
    }
    my.away = my.going = true;
    my.toX = originX() + xFine;
    my.toY = originY() + yFine;
}

double PadSky::glide(double push, bool near_, double seconds) { return push * push * FASTEST * (near_ ? NEAR_SPEED : 1.0) * seconds; }

void PadSky::frame(double seconds, bool stick) {
    Hidden& my = *hidden;
    if (!on()) {
        my.away = false;
        return;
    }
    my.time += seconds;
    // taken elsewhere: the marker comes along
    const int px = theClient().camera.originX + theClient().players.self->steps[0].x, py = theClient().camera.originY + theClient().players.self->steps[0].y;
    if (std::max(std::abs(px - my.playerX), std::abs(py - my.playerY)) > 8 || theClient().user.plane != my.plane) my.away = false;
    my.playerX = px;
    my.playerY = py;
    my.plane = theClient().user.plane;
    const Gamepad::Stick s = Gamepad::leftStick();
    const double push = stick ? std::sqrt(s.x * s.x + s.y * s.y) : 0.0;
    int targetX, targetY;
    const bool target = theClient().padTargets.where(targetX, targetY);
    if (push > 0.0) {
        if (!my.away) moveTo(theClient().players.self->xFine, theClient().players.self->yFine);
        my.going = false;
        double east, north;
        PadWalk::onMap(s.x / push, s.y / push, theClient().camera.yaw, east, north);
        const double far = glide(push, target, seconds) * 128.0;
        my.x += east * far;
        my.y += north * far;
    } else if (my.away) {
        // the stick let go over something settles on it
        if (!my.going && target) {
            my.toX = originX() + targetX;
            my.toY = originY() + targetY;
        }
        if (my.going || target) {
            const double part = std::min(1.0, SETTLE * seconds);
            my.x += (my.toX - my.x) * part;
            my.y += (my.toY - my.y) * part;
            if (std::fabs(my.toX - my.x) + std::fabs(my.toY - my.y) < 4.0) my.going = false;
        }
    }
    // neither too far, nor off the loaded map
    const double most = FURTHEST * 128.0, middleX = originX() + theClient().players.self->xFine, middleY = originY() + theClient().players.self->yFine;
    my.x = std::max(std::max(middleX - most, originX() + 256.0), std::min(my.x, std::min(middleX + most, originX() + 13000.0)));
    my.y = std::max(std::max(middleY - most, originY() + 256.0), std::min(my.y, std::min(middleY + most, originY() + 13000.0)));
}

void PadSky::draw(int left, int top, int width, int height, bool target) {
    Hidden& my = *hidden;
    if (!on()) return;
    const int colour = target ? 0xFFC83C : 0xF4F4F4, atX = x(), atY = y();
    // a ring with four ticks pointing in, breathing a little
    const double radius = 50.0 + 4.0 * std::sin(my.time * 3.0);
    int lastX = 0, lastY = 0;
    bool last = false;
    for (int i = 0; i <= 24; i++) {
        const double a = i * PI / 12.0;
        int sx, sy;
        const bool seen = theClient().padTargets.project(atX + (int)(std::cos(a) * radius), atY + (int)(std::sin(a) * radius), 0, sx, sy);
        if (seen && last) {
            PadDraw::line(lastX, lastY + 1, sx, sy + 1, 0);
            PadDraw::line(lastX, lastY, sx, sy, colour);
            PadDraw::line(lastX, lastY - 1, sx, sy - 1, colour);
        }
        int inX, inY;
        if (i < 24 && i % 6 == 3 && seen && theClient().padTargets.project(atX + (int)(std::cos(a) * radius * 0.55), atY + (int)(std::sin(a) * radius * 0.55), 0, inX, inY)) {
            PadDraw::line(inX, inY + 1, sx, sy + 1, 0);
            PadDraw::line(inX, inY, sx, sy, colour);
        }
        last = seen;
        lastX = sx;
        lastY = sy;
    }
    if (!my.away) return;
    int px, py;
    if (theClient().padTargets.project(theClient().players.self->xFine, theClient().players.self->yFine, 100, px, py) && px > left && py > top && px < left + width && py < top + height) return;
    // the player is out of sight: an arrow near the edge, their way
    const double yaw = theClient().camera.yaw * PI / 1024.0, dx = theClient().players.self->xFine - atX, dy = theClient().players.self->yFine - atY;
    const double right = dx * std::cos(yaw) + dy * std::sin(yaw), up = dy * std::cos(yaw) - dx * std::sin(yaw), far = std::sqrt(right * right + up * up);
    if (far == 0.0) return;
    const double ux = right / far, uy = -up / far;
    const int x0 = left + width / 2 + (int)(ux * width * 0.36), y0 = top + height / 2 + (int)(uy * height * 0.32);
    for (int i = 0; i < 12; i++) {  // filled, from its point back
        const double w = i * 0.7;
        PadDraw::line(x0 - (int)(ux * i + uy * w), y0 - (int)(uy * i - ux * w), x0 - (int)(ux * i - uy * w), y0 - (int)(uy * i + ux * w), 0xFFC83C);
    }
    static const Text YOU = "You";
    PadDraw::text(YOU, x0 - (int)(ux * 28) - PadDraw::textWidth(YOU) / 2, y0 - (int)(uy * 24) - 8, 0xFFFFFF);
}

} // namespace rt4
