// Plays input for tests, and takes pictures of the window. Options of the program:
//   -Drt4.screenshot=<file.png>, -Drt4.screenshotAfter=<ms>, -Drt4.exitAfter=<ms>
//   -Drt4.click=x,y@ms[;x,y@ms...]: left clicks in the window, ms after the start
//   -Drt4.control=<file>: plays the commands appended to a file while the client runs, one a line, in order.
//   -Drt4.frameTimes=<file>: writes when each frame was done, in microseconds, one a line
// Input is not played on a public server (allowPlayedInput); wait, shot and quit are.
// Each command is given time to reach the game (a click needs the mouse there a cycle before):
//   move x y | click x y [right] | drag x1 y1 x2 y2 | key <SDL key name> [ms] | text <words>
//   pad <button> [ms] | hold <button> | release <button> | stick left|right <x> <y> <ms> (-1 to 1, up positive)
//   wheel <x> <y> <turns> (positive is up) | wait <ms> | shot <file.png> | quit
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <fstream>

#include "platform/Gamepad.h"
#include "core/Options.h"
#include "platform/Platform.h"
#include "platform/WindowState.h"

namespace platform {

namespace {

struct Step {
    Uint32 delay;  // after the one before
    std::function<void()> run;
};
std::deque<Step> s_steps;
Uint32 s_window = 0;   // that gets the input
Uint32 s_buttons = 0;  // of the mouse, held

void later(Uint32 delay, const std::function<void()>& run) { s_steps.push_back(Step{delay, run}); }

std::atomic<bool> s_isAllowed(true);

bool mayPlay() {
    if (s_isAllowed) return true;
    static bool isTold = false;
    if (!isTold) std::printf("platform: input isn't played on this server\n");
    isTold = true;
    return false;
}

void play(const SDL_Event& e) {
    if (mayPlay()) handleEvent(e);
}

void moveMouse(int x, int y) {
    SDL_Event e = {};
    e.type = SDL_MOUSEMOTION;
    e.motion.windowID = s_window;
    e.motion.state = s_buttons;
    e.motion.x = x;
    e.motion.y = y;
    play(e);
}

void pressMouse(int x, int y, Uint8 button, bool isDown) {
    SDL_Event e = {};
    e.type = isDown ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
    e.button.windowID = s_window;
    e.button.button = button;
    e.button.state = isDown ? SDL_PRESSED : SDL_RELEASED;
    e.button.clicks = 1;
    e.button.x = x;
    e.button.y = y;
    s_buttons = isDown ? s_buttons | SDL_BUTTON(button) : s_buttons & ~(Uint32)SDL_BUTTON(button);
    play(e);
}

void pressKey(SDL_Keycode key, bool isDown) {
    SDL_Event e = {};
    e.type = isDown ? SDL_KEYDOWN : SDL_KEYUP;
    e.key.windowID = s_window;
    e.key.keysym.sym = key;
    play(e);
}

void type(char c) {
    SDL_Event e = {};
    e.type = SDL_TEXTINPUT;
    e.text.windowID = s_window;
    e.text.text[0] = c;
    play(e);
}

void pressPad(const std::string& button, bool isDown) {
    if (!mayPlay()) return;
    if (!Gamepad::press(button, isDown)) std::printf("platform: unknown button %s\n", button.c_str());
}

void takePicture(const std::string& path) {
    WindowState* const state = frontWindow();
    if (state == nullptr) return;
    std::lock_guard<std::mutex> lock(state->lock);
    state->capturePath = path;
    state->isChanged = true;
}

// Takes the number at the end off, if there is one.
int numberAtEnd(std::string& text, int otherwise) {
    const std::string::size_type space = text.rfind(' ');
    int number;
    if (space == std::string::npos || std::sscanf(text.c_str() + space, "%d", &number) != 1) return otherwise;
    text.resize(space);
    return number;
}

// False if there is no such command.
bool queueCommand(const std::string& line) {
    const std::string::size_type space = line.find(' ');
    const std::string name = line.substr(0, space);
    std::string rest = space == std::string::npos ? std::string() : line.substr(space + 1);
    int x = 0, y = 0, x2 = 0, y2 = 0;
    const int numbers = std::sscanf(rest.c_str(), "%d %d %d %d", &x, &y, &x2, &y2);
    if (name == "move" && numbers >= 2) {
        later(0, [=] { moveMouse(x, y); });
    } else if (name == "click" && numbers >= 2) {
        const Uint8 button = rest.find("right") != std::string::npos ? SDL_BUTTON_RIGHT : SDL_BUTTON_LEFT;
        later(0, [=] { moveMouse(x, y); });
        later(100, [=] { pressMouse(x, y, button, true); });
        later(100, [=] { pressMouse(x, y, button, false); });
    } else if (name == "drag" && numbers == 4) {
        later(0, [=] { moveMouse(x, y); });
        later(100, [=] { pressMouse(x, y, SDL_BUTTON_LEFT, true); });
        for (int i = 1; i <= 10; i++) later(i == 1 ? 200 : 40, [=] { moveMouse(x + (x2 - x) * i / 10, y + (y2 - y) * i / 10); });
        later(140, [=] { pressMouse(x2, y2, SDL_BUTTON_LEFT, false); });
    } else if (name == "key") {
        const int time = numberAtEnd(rest, 60);
        const SDL_Keycode key = SDL_GetKeyFromName(rest.c_str());
        if (key == SDLK_UNKNOWN) std::printf("platform: unknown key %s\n", rest.c_str());
        later(20, [=] { pressKey(key, true); });
        later((Uint32)time, [=] { pressKey(key, false); });
    } else if (name == "text") {
        for (char c : rest) later(40, [=] { type(c); });
    } else if (name == "pad") {
        const int time = numberAtEnd(rest, 80);
        later(20, [=] { pressPad(rest, true); });
        later((Uint32)time, [=] { pressPad(rest, false); });
    } else if (name == "hold" || name == "release") {
        later(20, [=] { pressPad(rest, name == "hold"); });
    } else if (name == "stick") {
        char side[8] = "";
        float right = 0, up = 0;
        int time = 0;
        if (std::sscanf(rest.c_str(), "%7s %f %f %d", side, &right, &up, &time) != 4) return false;
        const std::string stick = side;
        later(20, [=] { if (mayPlay()) Gamepad::move(stick, right, up); });
        later((Uint32)time, [=] { if (mayPlay()) Gamepad::move(stick, 0, 0); });
    } else if (name == "wheel" && numbers == 3) {
        later(0, [=] { moveMouse(x, y); });
        later(60, [=] {
            SDL_Event e = {};
            e.type = SDL_MOUSEWHEEL;
            e.wheel.windowID = s_window;
            e.wheel.y = x2;
            play(e);
        });
    } else if (name == "wait") {
        later((Uint32)std::atoi(rest.c_str()), [] {});
    } else if (name == "shot") {
        later(60, [=] { takePicture(rest); });
    } else if (name == "quit") {
        later(0, [] { platform::exit(0); });
    } else {
        return false;
    }
    return true;
}

void playCommands(Uint32 elapsed) {
    static std::string path;
    static const bool isWanted = rt4::options::get("rt4.control", path);
    if (!isWanted) return;
    static std::streamoff read = 0;
    static Uint32 last = 0;  // when the previous step ran
    std::ifstream file(path, std::ios::binary);
    file.seekg(read);
    // only whole lines: the last one may be in the middle of being written
    for (std::string line; std::getline(file, line) && !file.eof();) {
        read += (std::streamoff)line.size() + 1;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (s_steps.empty()) last = elapsed;
        if (line.empty() || queueCommand(line)) continue;
        std::printf("platform: bad command: %s\n", line.c_str());
        std::fflush(stdout);
    }
    while (s_window != 0 && !s_steps.empty() && elapsed - last >= s_steps.front().delay) {
        const Step step = s_steps.front();
        s_steps.pop_front();
        last = elapsed;
        step.run();
    }
}

struct Click {
    int x, y;
    Uint32 at;
};

void playClicks(Uint32 elapsed) {
    static const std::vector<Click> clicks = [] {
        std::vector<Click> all;
        std::string text;
        rt4::options::get("rt4.click", text);
        for (std::string::size_type at = 0; at < text.size(); at = std::min(text.find(';', at), text.size() - 1) + 1) {
            Click click;
            if (std::sscanf(text.c_str() + at, "%d,%d@%u", &click.x, &click.y, &click.at) == 3) all.push_back(click);
        }
        return all;
    }();
    static size_t next = 0;
    for (; next < clicks.size() && elapsed >= clicks[next].at; next++) {
        const Click& click = clicks[next];
        if (s_window == 0) continue;
        moveMouse(click.x, click.y);
        pressMouse(click.x, click.y, SDL_BUTTON_LEFT, true);
        pressMouse(click.x, click.y, SDL_BUTTON_LEFT, false);
        std::printf("platform: click %d,%d\n", click.x, click.y);
        std::fflush(stdout);
    }
}

// A number of milliseconds; whether it is over
bool isOver(const char* option, const char* otherwise, Uint32 elapsed) {
    std::string value = otherwise;
    rt4::options::get(option, value);
    return !value.empty() && elapsed >= (Uint32)std::atoi(value.c_str());
}

} // namespace

void allowPlayedInput(bool isAllowed) { s_isAllowed = isAllowed; }

void noteFrame() {
    static std::FILE* const file = [] {
        std::string path;
        return rt4::options::get("rt4.frameTimes", path) ? std::fopen(path.c_str(), "w") : nullptr;
    }();
    if (file == nullptr) return;
    static int count = 0;
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    std::fprintf(file, "%lld\n", (long long)std::chrono::duration_cast<std::chrono::microseconds>(now).count());
    if (++count % 100 == 0) std::fflush(file);
}

void runTestControl(Uint32 elapsed) {
    WindowState* const state = frontWindow();
    s_window = state == nullptr ? 0 : SDL_GetWindowID(state->window);
    playClicks(elapsed);
    playCommands(elapsed);
    static std::string picture;
    static bool isPictureWanted = rt4::options::get("rt4.screenshot", picture);
    if (isPictureWanted && isOver("rt4.screenshotAfter", "5000", elapsed)) {
        isPictureWanted = false;
        takePicture(picture);
    }
    if (isOver("rt4.exitAfter", "", elapsed)) platform::exit(0);
}

} // namespace platform
