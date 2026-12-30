// See PadSettings.h.
#include "gamepad/PadSettings.h"

#include "client/Client.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include "core/PortFile.h"
#include "net/ServerList.h"

namespace rt4 {

namespace {

using platform::Gamepad;

const char* const FILE_NAME = "gamepad.txt";
const char* const WAYS[] = {"shortcutUp", "shortcutDown", "shortcutLeft", "shortcutRight"};

int number(const std::string& s, int least, int most, int otherwise) {
    const int n = std::atoi(s.c_str());
    return n >= least && n <= most ? n : otherwise;
}

} // namespace

struct PadSettings::Hidden {
    PadSettings::Values now;
};

namespace {

typedef PadSettings::Hidden Hidden;

void use(Hidden& my) {
    Gamepad::deadZone(my.now.deadZone / 100.0f);
    Gamepad::assign(my.now.buttons);
}

} // namespace

PadSettings::PadSettings(Client& client) : client_(client), hidden(new Hidden()) {}
PadSettings::~PadSettings() = default;

PadSettings::Values::Values() : sky(false), queue(true), snap(false), doors(true), cameraSpeed(100), deadZone(20), invertTilt(false), vibration(true) {
    for (int i = 0; i < Gamepad::BUTTONS; i++) buttons[i] = i;
}

void PadSettings::stepButton(Values& v, int button, int by) {
    int to = v.buttons[button];
    do to = (to + by + Gamepad::BUTTONS) % Gamepad::BUTTONS;
    while (!Gamepad::movable((Gamepad::Button)to));
    for (int i = 0; i < Gamepad::BUTTONS; i++)
        if (v.buttons[i] == to) v.buttons[i] = v.buttons[button];
    v.buttons[button] = to;
}

PadSettings::Values& PadSettings::now() { Hidden& my = *hidden; return my.now; }

bool PadSettings::opensDoors() { Hidden& my = *hidden; return my.now.doors && !client_.servers.isPublic(); }

bool PadSettings::queuesActions() { Hidden& my = *hidden; return my.now.queue && !client_.servers.isPublic(); }

void PadSettings::load() {
    Hidden& my = *hidden;
    my.now = parse(PortFile::read(FILE_NAME));
    use(my);
}

void PadSettings::save() {
    Hidden& my = *hidden;
    PortFile::write(FILE_NAME, format(my.now));
    use(my);
}

std::string PadSettings::format(const Values& v) {
    std::string s;
    s += std::string("leftStick=") + (v.sky ? "sky" : "direct") + "\n";
    s += std::string("actionQueue=") + (v.queue ? "on" : "off") + "\n";
    s += std::string("cursorSnap=") + (v.snap ? "on" : "off") + "\n";
    s += std::string("openDoors=") + (v.doors ? "on" : "off") + "\n";
    s += "cameraSpeed=" + std::to_string(v.cameraSpeed) + "\n";
    s += std::string("invertTilt=") + (v.invertTilt ? "on" : "off") + "\n";
    s += "deadZone=" + std::to_string(v.deadZone) + "\n";
    s += std::string("vibration=") + (v.vibration ? "on" : "off") + "\n";
    s += "buttons=";
    for (int i = 0; i < Gamepad::BUTTONS; i++) s += (i ? "," : "") + std::to_string(v.buttons[i]);
    s += "\n";
    for (int i = 0; i < 4; i++) {
        const Shortcut& c = v.shortcuts[i];
        if (c.component != -1) s += std::string(WAYS[i]) + "=" + std::to_string(c.component) + "," + std::to_string(c.child) + "," + std::to_string(c.item) + "\n";
    }
    return s;
}

PadSettings::Values PadSettings::parse(const std::string& text) {
    std::map<std::string, std::string> found;
    for (size_t at = 0; at < text.size();) {
        size_t end = text.find('\n', at);
        if (end == std::string::npos) end = text.size();
        std::string line = text.substr(at, end - at);
        at = end + 1;
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        const size_t equals = line.find('=');
        if (equals != std::string::npos) found[line.substr(0, equals)] = line.substr(equals + 1);
    }
    Values v;
    v.sky = found["leftStick"] == "sky";
    v.queue = found["actionQueue"] != "off";
    v.snap = found["cursorSnap"] == "on";
    v.doors = found["openDoors"] != "off";
    v.cameraSpeed = number(found["cameraSpeed"], 25, 300, v.cameraSpeed);
    v.deadZone = number(found["deadZone"], 5, 50, v.deadZone);
    v.invertTilt = found["invertTilt"] == "on";
    v.vibration = found["vibration"] != "off";
    int buttons[Gamepad::BUTTONS], count = 0;
    bool seen[Gamepad::BUTTONS] = {}, good = true;
    const std::string& list = found["buttons"];
    for (size_t at = 0; at < list.size() && count < Gamepad::BUTTONS; count++) {
        const int b = std::atoi(list.c_str() + at);
        good = good && b >= 0 && b < Gamepad::BUTTONS && !seen[b] && (b == count || Gamepad::movable((Gamepad::Button)count));
        if (!good) break;
        seen[b] = true;
        buttons[count] = b;
        const size_t comma = list.find(',', at);
        at = comma == std::string::npos ? list.size() : comma + 1;
    }
    if (good && count == Gamepad::BUTTONS) std::copy(buttons, buttons + count, v.buttons);
    for (int i = 0; i < 4; i++) {
        Shortcut c;
        if (std::sscanf(found[WAYS[i]].c_str(), "%d,%d,%d", &c.component, &c.child, &c.item) == 3 && c.component >= 0) v.shortcuts[i] = c;
    }
    return v;
}

} // namespace rt4
