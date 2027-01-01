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
#include "ui/Cross.h"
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

const int RING = 24;  // lines around the place

struct Ring {
    double x[RING + 1], y[RING + 1];
    Ring() {
        for (int i = 0; i <= RING; i++) {
            x[i] = std::cos(i * PI / 12.0);
            y[i] = std::sin(i * PI / 12.0);
        }
    }
};

double originX(Client& client) { return client.camera.originX * 128.0; }
double originY(Client& client) { return client.camera.originY * 128.0; }

} // namespace

bool PadSky::on() { return client_.padSettings.now().sky && client_.padControls.playing(); }

struct PadSky::Hidden {
    bool away = false, going = false;
    double x = 0.0, y = 0.0;        // in fine units, on the whole world's map: the loaded part of it changes
    double toX = 0.0, toY = 0.0;    // while going
    int playerX = 0, playerY = 0;  // tiles
    int plane = -1;
    double pressX = 0.0, pressY = 0.0;  // where the mark for a click is
    int markedFor = -1;  // milliseconds, as Cross has them; -1 for no mark
    double time = 0.0;
};

namespace {

typedef PadSky::Hidden Hidden;

void placeMark(Client& client, Hidden& my) {
    if (my.markedFor == -1) return;
    if (client.cross.type == Cross::NONE || client.cross.milliseconds < my.markedFor) {  // over, or another one
        my.markedFor = -1;
        return;
    }
    my.markedFor = client.cross.milliseconds;
    if (!client.padTargets.project((int)(my.pressX - originX(client)), (int)(my.pressY - originY(client)), 0, client.cross.x, client.cross.y)) client.cross.type = Cross::NONE;
}

} // namespace

PadSky::PadSky(Client& client) : client_(client), hidden(new Hidden()) {}
PadSky::~PadSky() = default;

bool PadSky::away() { Hidden& my = *hidden; return my.away && on(); }

void PadSky::toggle() {
    Hidden& my = *hidden;
    client_.padSettings.now().sky = !client_.padSettings.now().sky;
    client_.padSettings.save();
    my.away = false;
}

void PadSky::comeBack() { Hidden& my = *hidden; my.away = my.going = false; }

int PadSky::x() { Hidden& my = *hidden; return away() ? (int)(my.x - originX(client_)) : client_.players.self->xFine; }

int PadSky::y() { Hidden& my = *hidden; return away() ? (int)(my.y - originY(client_)) : client_.players.self->yFine; }

void PadSky::moveTo(int xFine, int yFine) {
    Hidden& my = *hidden;
    if (!my.away) {
        my.x = originX(client_) + client_.players.self->xFine;
        my.y = originY(client_) + client_.players.self->yFine;
    }
    my.away = my.going = true;
    my.toX = originX(client_) + xFine;
    my.toY = originY(client_) + yFine;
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
    const int px = client_.camera.originX + client_.players.self->steps[0].x, py = client_.camera.originY + client_.players.self->steps[0].y;
    if (std::max(std::abs(px - my.playerX), std::abs(py - my.playerY)) > 8 || client_.user.plane != my.plane) my.away = false;
    my.playerX = px;
    my.playerY = py;
    my.plane = client_.user.plane;
    const Gamepad::Stick s = Gamepad::leftStick();
    const double push = stick ? std::sqrt(s.x * s.x + s.y * s.y) : 0.0;
    int targetX, targetY;
    const bool target = client_.padSettings.now().snap && client_.padTargets.where(targetX, targetY);
    if (push > 0.0) {
        if (!my.away) moveTo(client_.players.self->xFine, client_.players.self->yFine);
        my.going = false;
        double east, north;
        PadWalk::onMap(s.x / push, s.y / push, client_.camera.yaw, east, north);
        const double far = glide(push, target, seconds) * 128.0;
        my.x += east * far;
        my.y += north * far;
    } else if (my.away) {
        // the stick let go over something settles on it
        if (!my.going && target) {
            my.toX = originX(client_) + targetX;
            my.toY = originY(client_) + targetY;
        }
        if (my.going || target) {
            const double part = std::min(1.0, SETTLE * seconds);
            my.x += (my.toX - my.x) * part;
            my.y += (my.toY - my.y) * part;
            if (std::fabs(my.toX - my.x) + std::fabs(my.toY - my.y) < 4.0) my.going = false;
        }
    }
    // neither too far, nor off the loaded map
    const double most = FURTHEST * 128.0, middleX = originX(client_) + client_.players.self->xFine, middleY = originY(client_) + client_.players.self->yFine;
    my.x = std::max(std::max(middleX - most, originX(client_) + 256.0), std::min(my.x, std::min(middleX + most, originX(client_) + 13000.0)));
    my.y = std::max(std::max(middleY - most, originY(client_) + 256.0), std::min(my.y, std::min(middleY + most, originY(client_) + 13000.0)));
}

void PadSky::markPress() {
    Hidden& my = *hidden;
    if (!away() || client_.cross.type == Cross::NONE) return;
    my.pressX = my.x;
    my.pressY = my.y;
    my.markedFor = client_.cross.milliseconds;
    placeMark(client_, my);
}

void PadSky::draw(int left, int top, int width, int height, bool target) {
    Hidden& my = *hidden;
    if (!on()) return;
    placeMark(client_, my);
    const int colour = target ? 0xFFC83C : 0xF4F4F4, atX = x(), atY = y();
    // a ring with four ticks pointing in, breathing a little
    const double radius = 50.0 + 4.0 * std::sin(my.time * 3.0);
    static const Ring ring;
    int lastX = 0, lastY = 0;
    bool last = false;
    for (int i = 0; i <= RING; i++) {
        const double toX = ring.x[i] * radius, toY = ring.y[i] * radius;
        int sx, sy;
        const bool seen = client_.padTargets.project(atX + (int)toX, atY + (int)toY, 0, sx, sy);
        if (seen && last) {
            PadDraw::line(client_, lastX, lastY + 1, sx, sy + 1, 0);
            PadDraw::line(client_, lastX, lastY, sx, sy, colour);
            PadDraw::line(client_, lastX, lastY - 1, sx, sy - 1, colour);
        }
        int inX, inY;
        if (i < RING && i % 6 == 3 && seen && client_.padTargets.project(atX + (int)(toX * 0.55), atY + (int)(toY * 0.55), 0, inX, inY)) {
            PadDraw::line(client_, inX, inY + 1, sx, sy + 1, 0);
            PadDraw::line(client_, inX, inY, sx, sy, colour);
        }
        last = seen;
        lastX = sx;
        lastY = sy;
    }
    if (!my.away) return;
    int px, py;
    if (client_.padTargets.project(client_.players.self->xFine, client_.players.self->yFine, 100, px, py) && px > left && py > top && px < left + width && py < top + height) return;
    // the player is out of sight: an arrow near the edge, their way
    const double yaw = client_.camera.yaw * PI / 1024.0, dx = client_.players.self->xFine - atX, dy = client_.players.self->yFine - atY;
    const double right = dx * std::cos(yaw) + dy * std::sin(yaw), up = dy * std::cos(yaw) - dx * std::sin(yaw), far = std::sqrt(right * right + up * up);
    if (far == 0.0) return;
    const double ux = right / far, uy = -up / far;
    const int x0 = left + width / 2 + (int)(ux * width * 0.36), y0 = top + height / 2 + (int)(uy * height * 0.32);
    for (int i = 0; i < 12; i++) {  // filled, from its point back
        const double w = i * 0.7;
        PadDraw::line(client_, x0 - (int)(ux * i + uy * w), y0 - (int)(uy * i - ux * w), x0 - (int)(ux * i - uy * w), y0 - (int)(uy * i + ux * w), 0xFFC83C);
    }
    static const Text YOU = "You";
    PadDraw::text(client_, YOU, x0 - (int)(ux * 28) - PadDraw::textWidth(client_, YOU) / 2, y0 - (int)(uy * 24) - 8, 0xFFFFFF);
}

} // namespace rt4
