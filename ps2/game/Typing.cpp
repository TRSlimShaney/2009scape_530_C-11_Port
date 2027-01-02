// For tests, with -DPROFILE: what typed.txt in the game's folder says is typed in, such as "60 ::tele 3213 3428" for the 60th
// second. Each line is printed as it is typed, with the memory in use. Two kinds of lines aren't typed: "set distance 2" changes a
// setting, and "measure 8 name" turns the camera around once in 8 seconds and prints how busy the processor was meanwhile;
// with a name that begins with "still" the camera stays as it is.
#include "Typing.h"

#ifdef PROFILE
#include <malloc.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <string>
#include <vector>

#include "client/Client.h"
#include "config/ConsoleProfile.h"
#include "config/Preferences.h"
#include "config/SeqTypeList.h"
#include "core/MonotonicClock.h"
#include "core/PortFile.h"
#include "gamepad/PadDraw.h"
#include "gamepad/PadFocus.h"
#include "ps2/client/Live.h"
#include "ps2/client/Screen.h"
#include "ps2/game/Ticks.h"
#include "ui/DisplayMode.h"
#include "ui/GraphicsSettings.h"
#include "ui/Keyboard.h"
#include "ui/Cheat.h"
#include "world/Camera.h"
#include "world/NearModels.h"
#include "world/PathFinder.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/SceneGraph.h"

namespace typing {

namespace {

struct Line {
    int second;
    std::string text;
};

std::deque<Line> s_lines;
size_t s_typed = 0;

void read() {
    const std::string all = rt4::PortFile::read("typed.txt");
    for (size_t from = 0; from < all.size();) {
        size_t to = all.find('\n', from);
        if (to == std::string::npos) to = all.size();
        const std::string line = all.substr(from, to - from - (to > from && all[to - 1] == '\r' ? 1 : 0));
        const size_t space = line.find(' ');
        if (space != std::string::npos) s_lines.push_back({std::atoi(line.c_str()), line.substr(space + 1)});
        from = to + 1;
    }
    if (all.find(" measure ") != std::string::npos) ticks::onlyCount();
}

void set(rt4::Client& client, const std::string& name, int to) {
    using rt4::ConsoleProfile;
    rt4::Preferences& now = client.preferences;
    const struct mallinfo heap = mallinfo();
    std::printf("SET %s %d (heap: %d KB used, the largest hole %d)\n", name.c_str(), to, heap.uordblks / 1024, (int)heap.keepcost / 1024);
    if (name == "frames") {
        now.frameLimit = to;
        client.configureTargetFPS();
    } else if (name == "distance") {
        now.renderDistance = to;
        client.scene.visibility = now.sdViewTiles();
    } else if (name == "textures") rt4::GraphicsSettings::setHighDetailTextures(client, to != 0);
    else if (name == "decoration") rt4::GraphicsSettings::setGroundDecorations(client, to != 0);
    else if (name == "reload") client.setState(rt4::Client::LOADING_MAP);
    else if (name == "shadows") now.characterShadowsOn = to != 0;
    else if (name == "ground") now.manyGroundTextures = to != 0;
    else if (name == "smoothing") client.seqTypes.setTweening(now.tweening = to);
    else if (name == "motion") now.smoothMotion = to != 0;
    else if (name == "map") ConsoleProfile::setMapAlways(to != 0);
    else if (name == "wide") {
        ConsoleProfile::setWide(to != 0);
        client.useConsolePicture();
        client.updateCanvasSize();
        client.displayMode.canvasReplaceTime = rt4::MonotonicClock::currentTimeMillis() + 500;
    } else std::printf("SET: what is %s?\n", name.c_str());
}

struct Measuring {
    int64_t start = 0, last = 0;
    int length = 0;
    ticks::Load before = {};
    std::vector<int> pauses;  // between pictures, in ms
    int scenes = 0;
    double yaw = 0;
    int made = 0, dropped = 0;  // blocks of NearModels
} s_measuring;

// Whether it goes on
bool measure(rt4::Client& client, const std::string& what, int64_t now) {
    Measuring& my = s_measuring;
    const int scenes = (int)screen::scene().counts.scenes;
    if (my.start == 0) {
        my.start = my.last = now;
        my.length = std::atoi(what.c_str()) * 1000;
        my.before = ticks::load();
        my.pauses.clear();
        my.scenes = scenes;
        my.yaw = client.camera.yaw;
        my.made = client.nearModels.made;
        my.dropped = client.nearModels.dropped;
        return true;
    }
    if (scenes != my.scenes) {
        my.scenes = scenes;
        my.pauses.push_back((int)(now - my.last));
        my.last = now;
    }
    if (now - my.start < my.length) {
        if (what.find(" walk") != std::string::npos) {  // to the north and back, without turning
            static int64_t s_next = 0;
            if (now >= s_next && client.players.self != nullptr) {
                s_next = now + 500;
                const int y = client.players.self->steps[0].y + (now - my.start < my.length / 2 ? 8 : -8);
                client.pathFinder.walkToOrNear(client.players.self->steps[0].x, std::max(2, std::min(y, 101)), rt4::PathFinder::CLICK);
            }
            return true;
        }
        if (what.find(" still") == std::string::npos) client.camera.yaw = (double)((int)(my.yaw + (double)(now - my.start) * 2048 / my.length) & 2047);
        return true;
    }
    client.camera.yaw = my.yaw;
    const ticks::Load load = ticks::load();
    const float all = (float)(load.all - my.before.all);
    std::sort(my.pauses.begin(), my.pauses.end());
    const size_t count = my.pauses.size();
    const struct mallinfo heap = mallinfo();
    std::printf("MEASURED %-28s busy %5.1f %% (game %5.1f) %5.1f pictures a second, 19 of 20 within %d ms, longest %d, heap %d KB, blocks made %d dropped %d\n", what.c_str() + what.find(' ') + 1, 100 - 100 * (float)(load.nobody - my.before.nobody) / all,
                100 * (float)(load.game - my.before.game) / all, (float)count * 1000 / (float)(now - my.start), count == 0 ? 0 : my.pauses[count * 19 / 20], count == 0 ? 0 : my.pauses.back(), heap.uordblks / 1024, client.nearModels.made - my.made, client.nearModels.dropped - my.dropped);
    my.start = 0;
    return false;
}

} // namespace

void work(rt4::Client& client) {
    static bool isRead = false;
    if (!isRead) read();
    isRead = true;
    static int64_t s_last = 0;
    const int64_t now = rt4::MonotonicClock::currentTimeMillis();
    static const int64_t start = now;
    if (s_lines.empty() || now - start < s_lines.front().second * (int64_t)1000) return;
    if (s_lines.front().text.compare(0, 8, "measure ") == 0) {
        if (!measure(client, s_lines.front().text.substr(8), now)) s_lines.pop_front();
        return;
    }
    if (s_lines.front().text.compare(0, 8, "profile ") == 0) {  // the same, but with samples of where it is
        if (s_measuring.start == 0) ticks::forgetSamples();
        if (!measure(client, s_lines.front().text.substr(8), now)) s_lines.pop_front();
        return;
    }
    if (now - s_last < 60) return;
    s_last = now;
    const std::string& text = s_lines.front().text;
    if (text.compare(0, 6, "block ") == 0) {  // once the game is entered: what the server sends then has to wait
        if (client.state < rt4::Client::LOADING_MAP) return;
        while (rt4::MonotonicClock::currentTimeMillis() - now < std::atoi(text.c_str() + 6) * 1000) {}
        std::printf("BLOCKED\n");
        s_lines.pop_front();
        return;
    }
    if (text == "crash") __builtin_trap();
    if (text == "freeze") for (volatile int i = 0;; i = i + 1) {}
    if (text.compare(0, 4, "tab ") == 0) {  // one of PadWheel's
        client.padFocus.openTab(rt4::PadDraw::string(text.substr(4)));
        s_lines.pop_front();
        return;
    }
    if (text.compare(0, 4, "set ") == 0) {
        const size_t space = text.find(' ', 4);
        set(client, text.substr(4, space - 4), std::atoi(text.c_str() + space));
        s_lines.pop_front();
        return;
    }
    const bool isCommand = text.compare(0, 2, "::") == 0;  // not by way of the chat, which a conversation would cover
    if (isCommand) client.cheats.execute(rt4::PadDraw::string(text));
    if (!isCommand && s_typed < text.size()) {
        client.keyboard.type(-1, (unsigned char)text[s_typed++]);
        return;
    }
    if (!isCommand) client.keyboard.type(rt4::Keyboard::KEY_ENTER, -1);
    const struct mallinfo heap = mallinfo();
    std::printf("TYPED %s (heap: %d KB, %d used, at most %d since the last report, the largest hole %d)\n", text.c_str(), heap.arena / 1024, heap.uordblks / 1024, (int)heap.usmblks / 1024, (int)heap.keepcost / 1024);
    s_lines.pop_front();
    s_typed = 0;
}

} // namespace typing
#endif
