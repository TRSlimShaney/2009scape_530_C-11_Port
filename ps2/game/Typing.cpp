// For tests, with -DPROFILE: what typed.txt in the game's folder says is typed in, such as "60 ::tele 3213 3428" for the 60th
// second. Each line is printed as it is typed, with the memory in use.
#include "Typing.h"

#ifdef PROFILE
#include <malloc.h>

#include <cstdio>
#include <cstdlib>
#include <deque>
#include <string>

#include "client/Client.h"
#include "core/MonotonicClock.h"
#include "core/PortFile.h"
#include "gamepad/PadDraw.h"
#include "gamepad/PadFocus.h"
#include "ui/Keyboard.h"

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
}

} // namespace

void work(rt4::Client& client) {
    static bool isRead = false;
    if (!isRead) read();
    isRead = true;
    static int64_t s_last = 0;
    const int64_t now = rt4::MonotonicClock::currentTimeMillis();
    static const int64_t start = now;
    if (s_lines.empty() || now - start < s_lines.front().second * (int64_t)1000 || now - s_last < 60) return;
    s_last = now;
    const std::string& text = s_lines.front().text;
    if (text == "crash") __builtin_trap();
    if (text.compare(0, 4, "tab ") == 0) {  // one of PadWheel's
        client.padFocus.openTab(rt4::PadDraw::string(text.substr(4)));
        s_lines.pop_front();
        return;
    }
    if (s_typed < text.size()) {
        client.keyboard.type(-1, (unsigned char)text[s_typed++]);
        return;
    }
    client.keyboard.type(rt4::Keyboard::KEY_ENTER, -1);
    const struct mallinfo heap = mallinfo();
    std::printf("TYPED %s (heap: %d KB, %d used, at most %d since the last report, the largest hole %d)\n", text.c_str(), heap.arena / 1024, heap.uordblks / 1024, (int)heap.usmblks / 1024, (int)heap.keepcost / 1024);
    s_lines.pop_front();
    s_typed = 0;
}

} // namespace typing
#endif
