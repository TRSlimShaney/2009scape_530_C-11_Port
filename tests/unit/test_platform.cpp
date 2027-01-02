// Full screen and cursors on SDL's dummy video driver: a display that exists only in memory, so going full
// screen changes no real monitor. There is no Java golden: the AWT calls these stand for have no
// output to compare, so this checks what the client relies on.
#include <mutex>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <map>
#include <functional>
#include <string>
#include <vector>

#define SDL_MAIN_HANDLED
#include <SDL.h>

#include "../support/TheClient.h"
#include "ui/PortMenuPages.h"
#include "config/GlobalJsonConfig.h"
#include "core/MemoryUse.h"
#include "core/MonotonicClock.h"
#include "core/Timer.h"
#include "world/Camera.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/SmoothMotion.h"
#include "core/Array.h"
#include "core/Grid.h"
#include "core/QuickExit.h"
#include "audio/MidiPcmStream.h"
#include "audio/PackedSamples.h"
#include "audio/PcmSound.h"
#include "audio/SoundPcmStream.h"
#include "audio/Song.h"
#include "platform/Gamepad.h"
#include "platform/MidiOutput.h"
#include "ui/Keyboard.h"
#include "platform/Overlay.h"
#include "platform/Platform.h"
#include "platform/Scaling.h"
#include "platform/Keys.h"
#include "platform/Window.h"
#include "platform/WindowState.h"
#include "client/GameShell.h"
#include "config/ConsoleProfile.h"
#include "config/Preferences.h"
#include "config/SeqType.h"
#include "core/Buffer.h"
#include "core/Owned.h"
#include "gamepad/PadControls.h"
#include "gamepad/PadWalk.h"
#include "gamepad/PadFocus.h"
#include "gamepad/PadKeys.h"
#include "gamepad/PadQueue.h"
#include "graphics/AnimLoop.h"
#include "gamepad/PadSettings.h"
#include "gamepad/PadSky.h"
#include "gamepad/PadTargets.h"
#include "gamepad/PadWheel.h"
#include "net/PublicServer.h"
#include "net/ServerList.h"
#include "platform/Net.h"
#include "ui/FullScreen.h"
#include "config/SeqTypeList.h"

using rt4::Array;
using rt4::Ref;
using rt4::makeRef;

namespace {

void decodeAgain(const Array<int8_t>& file) {
    rt4::Buffer buffer(file);
    rt4::theClient().preferences.decode(buffer);
}

int failures = 0;

void expect(bool ok, const std::string& what) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str());
    if (!ok) failures++;
}

// The port menu's input: the game sees nothing pressed while it is open, but does see releases.
void overlay() {
    using platform::Overlay;
    auto key = [](Uint32 type, SDL_Keycode code) {
        SDL_Event e;
        std::memset(&e, 0, sizeof e);
        e.type = type;
        e.key.keysym.sym = code;
        return Overlay::capture(e);
    };
    auto button = [](Uint32 type, int x, int y) {
        SDL_Event e;
        std::memset(&e, 0, sizeof e);
        e.type = type;
        e.button.button = SDL_BUTTON_LEFT;
        e.button.x = x;
        e.button.y = y;
        return Overlay::capture(e);
    };
    Overlay::Input in;
    expect(!key(SDL_KEYDOWN, SDLK_a) && !key(SDL_KEYDOWN, SDLK_ESCAPE) && !button(SDL_MOUSEBUTTONDOWN, 1, 2), "closed: input is the game's");
    expect(key(SDL_KEYDOWN, SDLK_F10) && Overlay::isOpen() && key(SDL_KEYUP, SDLK_F10), "F10 opens it");
    expect(!button(SDL_MOUSEBUTTONUP, 1, 2) && !key(SDL_KEYUP, SDLK_a), "open: releases of what was held are the game's");
    expect(key(SDL_KEYDOWN, SDLK_a) && !Overlay::next(in), "open: other keys go nowhere");
    expect(key(SDL_KEYDOWN, SDLK_DOWN) && Overlay::next(in) && in.kind == Overlay::Input::KEY && in.x == Overlay::DOWN, "open: its keys");
    SDL_Event typed;
    std::memset(&typed, 0, sizeof typed);
    typed.type = SDL_TEXTINPUT;
    std::strcpy(typed.text.text, "a\xC3\xA9.");
    expect(Overlay::capture(typed) && Overlay::next(in) && in.kind == Overlay::Input::TEXT && in.x == 'a' && Overlay::next(in) && in.x == '.' && !Overlay::next(in), "open: ASCII text");
    expect(key(SDL_KEYDOWN, SDLK_BACKSPACE) && Overlay::next(in) && in.kind == Overlay::Input::KEY && in.x == Overlay::ERASE, "open: Backspace");
    expect(button(SDL_MOUSEBUTTONDOWN, 3, 4) && Overlay::next(in) && in.kind == Overlay::Input::CLICK && in.x == 3 && in.y == 4, "open: clicks");
    Overlay::close();
    expect(button(SDL_MOUSEBUTTONUP, 3, 4), "a click that closed it is all its own");
    expect(!key(SDL_KEYDOWN, SDLK_a) && !button(SDL_MOUSEBUTTONDOWN, 1, 2), "closed again");
}

// The preferences file is Java's until one of the port's settings is chosen, and those survive it.
void scaling() {
    using platform::Scaling;
    const Scaling::Box canvas = {417, 0, 765, 503};
    const Scaling::Box wide = Scaling::fit(1600, 900, canvas);
    expect(wide.height == 900 && wide.y == 0 && wide.width == 1369 && wide.x == 115 && Scaling::repeat(canvas, wide) == 2, "SD in a wide window");
    const Scaling::Box tall = Scaling::fit(1000, 2000, canvas);
    expect(tall.width == 1000 && tall.x == 0 && tall.height == 658 && tall.y == 671, "SD in a tall window");
    const Scaling::Box twice = Scaling::fit(1530, 1006, canvas), same = Scaling::fit(765, 503, canvas), small = Scaling::fit(400, 300, canvas);
    expect(twice.width == 1530 && twice.height == 1006 && Scaling::repeat(canvas, twice) == 2 && Scaling::repeat(canvas, same) == 1 && Scaling::repeat(canvas, small) == 1,
           "whole multiples");
    bool ok = true;
    for (int i = 0; i < canvas.width; i++) {  // the middle of each pixel as shown is that pixel
        int x = wide.x + (2 * i + 1) * wide.width / (2 * canvas.width), y = 0;
        Scaling::toCanvas(canvas, wide, x, y);
        ok = ok && x == canvas.x + i && y == 0;
    }
    expect(ok, "the mouse's place");
    int x = wide.x - 1, y = 899, x2 = wide.x + wide.width, y2 = 900;
    Scaling::toCanvas(canvas, wide, x, y);
    Scaling::toCanvas(canvas, wide, x2, y2);
    expect(x == canvas.x - 1 && y == 502 && x2 == canvas.x + 765 && y2 == 503, "beside the picture is beside the canvas");
}

void hudScale() {
    using rt4::GameShell;
    using rt4::Preferences;
    auto fit = [](int width, int height, int percent, int mode) {
        rt4::theClient().frameWidth = rt4::theClient().canvasWidth = width;
        rt4::theClient().frameHeight = rt4::theClient().canvasHeight = height;
        rt4::theClient().preferences.hudScale = percent;
        rt4::theClient().fitCanvas(mode);
    };
    fit(1600, 900, 100, 2);
    expect(!rt4::theClient().hudScaled() && rt4::theClient().canvasWidth == 1600 && rt4::theClient().windowWidth(3, 40) == 40 && rt4::theClient().windowX(-5) == -4, "100% is Java's");
    fit(1600, 900, 150, 2);
    bool meet = rt4::theClient().hudScaled() && rt4::theClient().canvasWidth == 1067 && rt4::theClient().canvasHeight == 600;
    for (int x = 0; x < rt4::theClient().canvasWidth; x++) meet = meet && rt4::theClient().windowX(x) + rt4::theClient().windowWidth(x, 1) == rt4::theClient().windowX(x + 1);
    expect(meet && rt4::theClient().windowX(1067) == 1600 && rt4::theClient().windowY(600) == 900, "150% fills the window");
    fit(1024, 768, 300, 3);
    expect(rt4::theClient().canvasWidth == 765 && rt4::theClient().canvasHeight == 574, "no smaller than the game needs");
    fit(1600, 900, 150, 1);
    expect(!rt4::theClient().hudScaled() && rt4::theClient().canvasWidth == 1600 && !platform::Scaling::fillsWindow(), "only a resizable canvas");
    rt4::Buffer file = rt4::theClient().preferences.encode();
    rt4::theClient().preferences.hudScale = 100;
    decodeAgain(file.data);
    expect(file.data.length() == 44 && rt4::theClient().preferences.hudScale == 150, "the HUD's scale read back");
    rt4::theClient().preferences.hudScale = 100;
}

void tweening() {
    using rt4::Preferences;
    using rt4::SeqType;
    Ref<SeqType> plain = makeRef<SeqType>(), marked = makeRef<SeqType>();
    marked->tween = true;
    rt4::theClient().seqTypes.setTweening(SeqType::OFF);
    expect(!plain->tweens(rt4::theClient()) && !marked->tweens(rt4::theClient()) && rt4::theClient().seqTypes.tweening() == SeqType::OFF, "no smoothing");
    rt4::theClient().seqTypes.setTweening(SeqType::GAME);
    expect(!plain->tweens(rt4::theClient()) && marked->tweens(rt4::theClient()) && rt4::theClient().seqTypes.tweening() == SeqType::GAME, "the game's own smoothing");
    rt4::theClient().seqTypes.setTweening(SeqType::ALL);
    expect(plain->tweens(rt4::theClient()) && marked->tweens(rt4::theClient()) && rt4::theClient().seqTypes.tweening() == SeqType::ALL, "all smoothed");
    rt4::theClient().preferences.tweening = SeqType::OFF;
    rt4::Buffer file = rt4::theClient().preferences.encode();
    rt4::theClient().preferences.tweening = 0;
    decodeAgain(file.data);
    expect(file.data.length() == 45 && file.offset == 45 && rt4::theClient().preferences.tweening == SeqType::OFF, "smoothing read back");
    rt4::theClient().preferences.tweening = 0;
}

// Sails that turn a quarter and start over
void loops() {
    using namespace rt4;
    Array<int8_t> bytes(1 + 2 * 5);  // an origin and what turns or slides around it, without bones
    bytes[0] = 2;
    bytes[2] = transformation::ROTATE;
    const auto baseOf = [&bytes](int type) {
        bytes[2] = (int8_t)type;
        return makeRef<AnimBase>(1, bytes);
    };
    const auto next = [](const Ref<AnimBase>& base, const std::vector<int>& values) {
        std::vector<Ref<AnimFrame>> loop;
        for (int value : values) {
            const Ref<AnimFrame> frame = makeRef<AnimFrame>(Array<int8_t>(3), base);
            if (value != 0) frame->moves.push_back(AnimFrame::Move{1, (int16_t)value, 0, 0, 0, 0});
            loop.push_back(frame);
        }
        const Ref<AnimFrameset> after = continueLoop(loop);
        if (after == nullptr) return -1;
        const std::vector<AnimFrame::Move> moves = after->frame(0)->moves;
        return moves.size() == 1 && moves[0].group == 1 && moves[0].y == 0 && loop[0]->moves.size() == (values[0] != 0 ? 1u : 0u) ? (int)moves[0].x : -2;
    };
    const Ref<AnimBase> turning = baseOf(transformation::ROTATE), sliding = baseOf(transformation::MOVE);
    expect(next(turning, {0, 64, 128, 192, 256, 320, 384, 448}) == 512, "sails turn on");
    expect(next(turning, {448, 384, 320, 256}) == 192, "and the other way round");
    expect(next(turning, {0, 256, 512, 768, 1024, 1280, 1536, 1792}) == -1, "a whole turn already does");
    expect(next(turning, {0, 40, 80, 40}) == -1 && next(turning, {0, 1, 2, 400}) == -1, "what swings goes back");
    expect(next(turning, {0, 64, 128}) == -1 && next(turning, {0, 0, 0, 0}) == -1, "too short, or still");
    expect(next(turning, {0, 128, 256, 384, 512}) == 512, "a last frame that looks like the first stays");
    expect(next(turning, {0, 512, 1024, 1536, 1}) == -1, "or is the first");
    int arm[3] = {1543, 1024, 1031};  // of someone firing a pot
    takeNearerAngles({1655, 0, 0}, arm);
    expect(arm[0] == 1529 && arm[1] == 0 && arm[2] == 7, "an arm goes the short way");
    takeNearerAngles({1655, 0, 0}, arm);
    expect(arm[0] == 1529 && arm[1] == 0 && arm[2] == 7, "and stays with it");
    expect(next(sliding, {10, 20, 30, 40}) == 50, "a belt slides on");
}

// Music for a MIDI device: a made-up one, which notes what it gets and when
void midiOutput() {
    using namespace rt4;
    struct Heard {
        std::mutex mutex;
        std::vector<std::pair<uint32_t, int64_t>> all;
        int64_t when(uint32_t message) {  // -1: it hasn't come
            std::lock_guard<std::mutex> lock(mutex);
            for (const auto& each : all) if (each.first == message) return each.second;
            return -1;
        }
    } heard;
    struct Port : platform::MidiOutput::Port {
        Heard& heard;
        const bool opens;
        Port(Heard& heard, bool opens) : heard(heard), opens(opens) {}
        bool open() override { return opens; }
        bool send(uint32_t message) override {
            std::lock_guard<std::mutex> lock(heard.mutex);
            heard.all.emplace_back(message, MonotonicClock::currentTimeMillis());
            return true;
        }
    };
    const auto make = [&heard](bool opens) { return std::unique_ptr<platform::MidiOutput>(new platform::MidiOutput(std::unique_ptr<platform::MidiOutput::Port>(new Port(heard, opens)))); };
    const uint32_t ON = 0x90 | 60 << 8 | 100 << 16, OFF = 0x80 | 60 << 8, VOLUME = 0xB0 | 7 << 8;

    // A note on, 240 ticks (a quarter of a second) later off; packed as in the cache
    const int packed[] = {0x00, 0x01, 0x07, 0, 0x81, 0x70, 0, 60, 0, 100, 0, 1, 480 >> 8, 480 & 0xFF};
    Array<int8_t> bytes((int)(sizeof packed / sizeof *packed));
    for (int i = 0; i < bytes.length(); i++) bytes[i] = (int8_t)packed[i];
    Buffer buffer(bytes);
    Song song(buffer);
    const Ref<MidiPcmStream> stream = makeRef<MidiPcmStream>();
    stream->setVolume(64);
    stream->setOutput(make(true));
    expect(stream->hasOutput(), "a device");
    stream->playSong(song);
    Array<int> mixed(22050);
    stream->read(mixed, 0, 22050);  // a second at once, as the game does
    expect(!stream->isPlaying(), "the song is over for the game");
    stream->stop();
    platform::sleep(800);
    const int64_t on = heard.when(ON), off = heard.when(OFF);
    expect(on != -1 && off - on > 200 && off - on < 320, "notes come at their time, to the end: " + std::to_string(off - on));
    expect(heard.when(VOLUME | 50 << 16) != -1, "half as loud for a quarter of the volume");
    expect(std::all_of(mixed.begin(), mixed.end(), [](int each) { return each == 0; }), "and the game's instruments are silent");

    heard.all.clear();
    stream->playSong(song);
    stream->read(mixed, 0, 22050);
    stream->playSong(song);  // cuts the first short: it isn't over yet for the device
    stream->read(mixed, 0, 2205);
    stream->stop();
    platform::sleep(400);
    expect(heard.when(0xB0 | 120 << 8) != -1, "silenced when stopped");

    // While the sound before it is still queued the mixer does each part only when it is due. Here it is held up for a moment.
    heard.all.clear();
    stream->playSong(song);
    for (int part = 0; part < 8; part++) {
        stream->read(mixed, 0, 22050 / 20);
        platform::sleep(part == 1 ? 200 : 50);
    }
    platform::sleep(400);
    const int64_t begun = heard.when(ON), ended = heard.when(OFF);
    expect(begun != -1 && ended - begun > 200 && ended - begun < 320, "a mixer that is held up isn't heard: " + std::to_string(ended - begun));
    stream->stop();
    stream->setOutput(make(false));
    platform::sleep(50);
    expect(!stream->hasOutput(), "one that can't be opened");
    stream->setOutput(nullptr);
    expect(platform::MidiOutput::open("no such device") == nullptr, "nor one that isn't there");
}

// W, A, S and D as arrow keys
void cameraLetters() {
    using rt4::Keyboard;
    Keyboard keys;
    const auto typed = [&keys] {
        std::string all;
        while (keys.nextKey()) if (keys.keyChar > 0) all += (char)keys.keyChar;
        return all;
    };
    const auto strike = [&keys](int key, char letter) {
        keys.press(key);
        keys.typeLetter(letter);
    };
    strike(Keyboard::KEY_W, 'w');
    keys.loop();
    expect(typed() == "w" && !keys.pressedKeys[Keyboard::KEY_UP], "letters are letters");
    keys.release(Keyboard::KEY_W);
    keys.lettersTurn = true;
    strike(Keyboard::KEY_A, 'A');
    strike(68, 'b');
    keys.loop();
    expect(typed() == "b" && keys.pressedKeys[Keyboard::KEY_LEFT] && !keys.pressedKeys[Keyboard::KEY_A], "four of them turn the camera");
    keys.lettersTurn = false;  // the message has begun while it is held
    strike(Keyboard::KEY_A, 'a');
    strike(Keyboard::KEY_S, 's');
    keys.loop();
    expect(typed() == "s", "one that is held isn't typed");
    keys.release(Keyboard::KEY_A);
    keys.loop();
    expect(!keys.pressedKeys[Keyboard::KEY_LEFT], "and is released as what it was");
}

// Packed samples are nearly the same, wherever one begins, and sound like the others at any speed, in a loop or not.
void packedSamples() {
    using rt4::PackedSamples;
    using rt4::PcmSound;
    using rt4::SoundPcmStream;
    const Array<int8_t> wave(3001);
    for (int i = 0; i < wave.length(); i++) wave[i] = (int8_t)std::lround(70 * std::sin(i * 0.05) + 40 * std::sin(i * 0.013));
    const PackedSamples packed(wave);
    std::vector<int16_t> all(3001);
    PackedSamples::Place from;
    packed.unpack(0, 3001, all.data(), from);
    int worst = 0;
    for (int i = 0; i < 3001; i++) worst = std::max(worst, std::abs(all[(size_t)i] - wave[i] * 256));
    expect(packed.length() == 3001 && worst < 700, "packed samples are near the others: " + std::to_string(worst));
    unsigned random = 5;
    const auto next = [&random](int below) { random = random * 1103515245 + 12345; return (int)(random >> 16) % below; };
    int wrong = 0;
    PackedSamples::Place place;
    int16_t part[600];
    for (int i = 0, at = 0; i < 3000; i++) {  // on from the last part, or anywhere
        at = next(4) == 0 || at > 2900 ? next(3000) : std::max(at - 1, 0);
        const int to = std::min(at + 1 + next(500), 3001);
        packed.unpack(at, to, part, place);
        for (int k = at; k < to; k++) wrong += part[k - at] != all[(size_t)k];
        at = to;
    }
    for (int at : {0, 27, 28, 29, 999, 1000, 2995}) {  // on from a place that was kept
        place = packed.placeOf(at);
        packed.unpack(at, at + 6, part, place);
        for (int k = 0; k < 6; k++) wrong += part[k] != all[(size_t)(at + k)];
    }
    expect(wrong == 0, "packed samples, a part at a time");

    double most = 0;
    for (const bool pingPong : {false, true}) for (const int loops : {0, 3, -1}) for (const int rate : {256, 100, 777, 40000, -300, -256}) {
        const Ref<PcmSound> whole = makeRef<PcmSound>(22050, wave, 1000, 2500, pingPong), small = whole->toPacked();
        const Ref<SoundPcmStream> one = SoundPcmStream::create(whole, rate, 128 * 64, 8192), other = SoundPcmStream::create(small, rate, 128 * 64, 8192);
        for (const Ref<SoundPcmStream>& stream : {one, other}) {
            stream->setLoops(loops);
            if (rate < 0) stream->setSamplePosition(2999 * 256);
        }
        for (int round = 0; round < 40; round++) {
            Array<int> a(512), b(512);
            one->read(a, 0, 256);
            other->read(b, 0, 256);
            for (int i = 0; i < 512; i++) most = std::max(most, std::fabs((double)a[i] - b[i]));
            if (one->samplePosition != other->samplePosition || one->finished != other->finished) wrong++;
        }
    }
    expect(wrong == 0, "packed samples are played as far");
    expect(most > 0 && most < 700 * 128 * 1.5, "packed samples sound the same: " + std::to_string(most));
}

void renderDistance() {
    using rt4::Preferences;
    Preferences& p = rt4::theClient().preferences;
    expect(p.viewDistance() == 7168 && p.viewFade() == 512.0f, "the usual render distance");
    p.renderDistance = Preferences::DRAW_TINY;
    expect(p.viewDistance() == 2560 && p.viewFade() < 190.0f && p.sdViewDistance() == 2100, "a tiny one");
    rt4::Buffer file = p.encode();
    p.renderDistance = Preferences::DRAW_NORMAL;
    decodeAgain(file.data);
    expect(file.data.length() == 47 && file.offset == 47 && p.renderDistance == Preferences::DRAW_TINY && p.smoothMotion, "render distance read back");
    file.data[46] = 9;
    decodeAgain(file.data);
    expect(p.renderDistance == Preferences::DRAW_NORMAL, "an unknown one is the usual");
    expect(p.sdViewDistance() == 3500 && p.sdViewTiles() == 25, "the usual one of standard detail");
    p.distanceFog = false;
    file = p.encode();
    p.distanceFog = true;
    decodeAgain(file.data);
    expect(file.data.length() == 48 && file.offset == 48 && !p.distanceFog && p.renderDistance == Preferences::DRAW_NORMAL, "no fog read back");
    p.distanceFog = true;
    p.sdResizable = true;
    file = p.encode();
    p.sdResizable = false;
    decodeAgain(file.data);
    expect(file.data.length() == 49 && p.sdResizable && p.windowMode == 0, "standard detail in a resizable window read back");
    p.sdResizable = false;
}

// A console's settings go over the player's, whose file they never reach, and the game's layout fits the small picture.
void consoleProfile() {
    using rt4::ConsoleProfile;
    using rt4::Preferences;
    rt4::Client& client = rt4::theClient();
    Preferences& p = client.preferences;
    const rt4::Buffer before = p.encode();
    const int mode = p.windowMode, limit = p.frameLimit;
    ConsoleProfile::turn(true);
    ConsoleProfile::begin(p);
    expect(p.windowMode == 2 && p.frameLimit == 20 && p.renderDistance == Preferences::DRAW_NEAR && !p.highDetailTextures && !p.showGroundDecorations && p.sceneryShadowsType == 0, "a console's settings");
    client.frameWidth = client.canvasWidth = ConsoleProfile::WIDTH;
    client.frameHeight = client.canvasHeight = ConsoleProfile::HEIGHT;
    client.fitCanvas(2);
    expect(client.canvasWidth == 765 && client.canvasHeight >= 503 && client.windowX(765) == 640 && client.windowY(client.canvasHeight) == 480, "the layout on a console's picture");
    ConsoleProfile::setWide(true);
    client.fitCanvas(2);
    expect(client.canvasWidth == 894 && client.canvasHeight == 503 && client.windowX(894) == 640 && client.windowY(503) == 480, "the layout for a 16:9 television");
    ConsoleProfile::turn(true, true);
    p.characterShadowsOn = false;  // as somebody may have it on a computer
    ConsoleProfile::begin(p);
    expect(p.characterShadowsOn, "a console starts with shadows under people");
    expect(p.windowMode == 0 && !ConsoleProfile::isWide() && ConsoleProfile::width() == 765 && ConsoleProfile::memory() == 32, "SD for a smaller console");
    expect(p.frameLimit == 20 && p.highDetailTextures && p.showGroundDecorations, "what SD has time for");
    ConsoleProfile::setFrameTarget(p, ConsoleProfile::FAST);
    expect(p.frameLimit == 30 && p.renderDistance == Preferences::DRAW_TINY && p.highDetailTextures && p.showGroundDecorations, "more frames, a nearer view");
    p.brightness = 1;
    p.hudScale = 150;
    p.windowMode = 3;
    const rt4::Buffer kept = p.encode(48);
    p.frameLimit = 60;
    p.brightness = 3;
    decodeAgain(kept.data);
    ConsoleProfile::fix(p);
    expect(p.frameLimit == 30 && p.brightness == 1 && p.renderDistance == Preferences::DRAW_TINY, "a console's settings are kept");
    expect(p.windowMode == 0 && p.hudScale == 100, "but for what it has no choice of");
    p.frameLimit = 60;
    ConsoleProfile::fix(p);
    expect(p.frameLimit == 30, "at most 30 frames on a console");
    p.frameLimit = 15;
    ConsoleProfile::fix(p);
    expect(p.frameLimit == 20, "and at least 20");
    ConsoleProfile::turn(false);
    expect(!ConsoleProfile::isWide(), "wide only on a console");
    ConsoleProfile::setWide(false);
    client.frameWidth = client.canvasWidth = ConsoleProfile::WIDTH;
    client.fitCanvas(2);
    expect(!client.hudScaled() && client.canvasWidth == ConsoleProfile::WIDTH, "a small window otherwise");
    decodeAgain(before.data);
    p.renderDistance = Preferences::DRAW_NORMAL;
    p.windowMode = mode;
    p.frameLimit = limit;
    p.smaa = -1;
}

// What is given and taken is counted, and the most between two looks.
void memoryUse() {
    using rt4::MemoryUse;
    const int64_t before = MemoryUse::bytes();
    MemoryUse::takePeak();
    MemoryUse::add(1000);
    MemoryUse::add(5000);
    MemoryUse::remove(5000);
    const int64_t more = MemoryUse::bytes() - before, peak = MemoryUse::takePeak() - before;
    expect(more >= 1000 && more < 1100 && peak >= 6000 && peak < 6100 && MemoryUse::takePeak() - before == more, "memory in use and its peak");
    MemoryUse::remove(1000);
    expect(MemoryUse::bytes() == before, "all given back");
}

// The pages of the picture's settings (the display's needs a window), which lead back to the first
void menuPages() {
    using rt4::PortMenuPages;
    PortMenuPages& pages = rt4::theClient().portMenuPages;
    for (const int page : {PortMenuPages::GRAPHICS, PortMenuPages::SCENE}) {
        pages.page = (PortMenuPages::Page)page;
        const std::vector<PortMenuPages::Row> rows = pages.rows();
        expect(rows.size() > 4 && rows.size() <= 16, "a page that fits the smallest window");
        for (const auto& row : rows) {
            expect(row.change || row.follow || row.choose, row.label + " does something");
            if (row.label == "Lighting detail" || row.label == "Distance fog") expect(!row.isUsable && row.value == "High Detail only", row.label + " in SD");
            if (row.label == "Render distance") expect(row.isUsable, "render distance in SD");
        }
        pages.back();
        expect(pages.page == PortMenuPages::SETTINGS, "back to the first page");
    }
}

void smoothMotion() {
    using namespace rt4;
    rt4::theClient().preferences.smoothMotion = false;
    const rt4::Buffer file = rt4::theClient().preferences.encode();
    rt4::theClient().preferences.smoothMotion = true;
    decodeAgain(file.data);
    expect(file.data.length() == 46 && file.offset == 46 && !rt4::theClient().preferences.smoothMotion, "smooth movement read back");
    rt4::theClient().preferences.smoothMotion = true;

    // Halfway through a step
    const Ref<Player> self = makeRef<Player>();
    const Ref<Player> wasSelf = rt4::theClient().players.self;
    const auto wasState = rt4::theClient().state;
    rt4::theClient().players.self = self;
    rt4::theClient().state = Client::PLAYING;
    self->xFine = 1000, self->yFine = 2000, self->currentAngle = 2040;
    {
        const SmoothMotion::Scope scope(rt4::theClient());
        expect(!rt4::theClient().smoothMotion.isOn() && self->xFine == 1000, "nothing is smoothed without the game's loop");
    }
    rt4::theClient().smoothMotion.beforeStep();
    rt4::theClient().smoothMotion.setPart(0.5);
    self->xFine = 1008, self->yFine = 1996, self->currentAngle = 8;
    {
        const SmoothMotion::Scope scope(rt4::theClient());
        expect(self->xFine == 1004 && self->yFine == 1998 && self->currentAngle == 0, "drawn halfway");
    }
    expect(self->xFine == 1008 && self->yFine == 1996 && self->currentAngle == 8, "and back where it is");
    self->xFine = 1008 - 10 * 128;
    rt4::theClient().camera.originX += 10;
    {
        const SmoothMotion::Scope scope(rt4::theClient());
        expect(self->xFine == 1004 - 10 * 128, "also when the map begins somewhere else");
    }
    rt4::theClient().camera.originX -= 10;
    {
        const SmoothMotion::Scope scope(rt4::theClient());
        expect(self->xFine == 1008 - 10 * 128, "but it doesn't slide where it jumped to");
    }
    rt4::theClient().state = wasState;
    rt4::theClient().players.self = wasSelf;

    // Steps that are looked for late come at their times all the same
    Timer timer;
    int steps = 0;
    const int64_t start = MonotonicClock::nanoseconds();
    while (MonotonicClock::nanoseconds() - start < INT64_C(150000000)) {
        steps += timer.count(20);
        platform::sleep(3);
    }
    steps += timer.count(20);
    const int due = (int)((MonotonicClock::nanoseconds() - start) / 20000000) + 1;
    expect(std::abs(steps - due) <= 1, "the game's steps: " + std::to_string(steps) + " of " + std::to_string(due));
}

// A controller of SDL's own making, plugged in and out.
void gamepad() {
    using platform::Gamepad;
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");  // the dummy driver's window has no focus
    auto pump = []() {
        SDL_Event e;
        SDL_GameControllerUpdate();
        SDL_PumpEvents();
        while (SDL_PeepEvents(&e, 1, SDL_GETEVENT, SDL_CONTROLLERAXISMOTION, SDL_CONTROLLERDEVICEREMOVED) > 0) Gamepad::handle(e);
    };
    Gamepad::init();
    pump();
    const bool others = Gamepad::connected();  // a real one
    const int index = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, SDL_CONTROLLER_AXIS_MAX, SDL_CONTROLLER_BUTTON_MAX, 0);
    expect(index >= 0, "a virtual controller");
    if (index < 0) return;
    pump();
    SDL_Joystick* pad = SDL_JoystickOpen(index);
    expect(pad && Gamepad::connected(), "plugged in");
    Gamepad::Button b;
    while (Gamepad::next(b)) {}
    // a trigger rests at the low end of a joystick's axis
    SDL_JoystickSetVirtualAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERLEFT, -32768);
    SDL_JoystickSetVirtualAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, -32768);
    pump();
    expect(!Gamepad::held(Gamepad::LT) && !Gamepad::next(b), "nothing pressed");
    SDL_JoystickSetVirtualButton(pad, SDL_CONTROLLER_BUTTON_START, 1);
    pump();
    expect(Gamepad::held(Gamepad::MENU) && Gamepad::next(b) && b == Gamepad::MENU && !Gamepad::next(b), "a button, once");
    SDL_Event moved;
    std::memset(&moved, 0, sizeof moved);
    moved.type = SDL_MOUSEMOTION;
    bool was = Gamepad::inUse();
    moved.motion.x = 500;
    Gamepad::handle(moved);
    moved.motion.x = 503;
    Gamepad::handle(moved);
    was = was && Gamepad::inUse();
    moved.motion.x = 520;
    Gamepad::handle(moved);
    expect(was && !Gamepad::inUse(), "in use until the mouse moves, more than a twitch");
    SDL_JoystickSetVirtualButton(pad, SDL_CONTROLLER_BUTTON_START, 0);
    SDL_JoystickSetVirtualAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 32767);
    SDL_JoystickSetVirtualAxis(pad, SDL_CONTROLLER_AXIS_LEFTY, -32768);
    SDL_JoystickSetVirtualAxis(pad, SDL_CONTROLLER_AXIS_RIGHTX, 3000);
    pump();
    expect(!Gamepad::held(Gamepad::MENU) && Gamepad::held(Gamepad::RT) && Gamepad::next(b) && b == Gamepad::RT, "a trigger");
    expect(Gamepad::leftStick().x == 0 && Gamepad::leftStick().y == 1 && Gamepad::rightStick().x == 0, "a stick up, and one at rest off centre");
    SDL_JoystickClose(pad);
    SDL_JoystickDetachVirtual(index);
    pump();
    expect(Gamepad::connected() == others && !Gamepad::held(Gamepad::RT) && Gamepad::leftStick().y == 0, "pulled out: nothing stays held");
    const Gamepad::Stick s = Gamepad::shape(0.8f, 0.8f);
    expect(s.x == s.y && s.x > 0.70f && s.x < 0.71f, "a stick in a corner is no further than 1");
    expect(Gamepad::press("lt", true) && Gamepad::held(Gamepad::LT) && Gamepad::press("LT", false) && !Gamepad::press("Z", true), "by name");
    while (Gamepad::next(b)) {}

    using platform::Overlay;
    Overlay::Input in;
    Overlay::press(Overlay::DOWN);
    Overlay::toggle();
    expect(Overlay::isOpen() && !Overlay::next(in), "a press before the menu is open isn't its");
    Overlay::press(Overlay::DOWN);
    expect(Overlay::next(in) && in.kind == Overlay::Input::KEY && in.x == Overlay::DOWN, "the controller's keys in the menu");
    auto keys = [&in]() {
        std::string all;
        while (Overlay::next(in)) all += in.kind == Overlay::Input::KEY ? "UDLREBX"[in.x] : '?';
        return all;
    };
    const float FRAME = 1 / 30.0f;
    for (int i = 0; i < 2; i++) {
        Gamepad::press("Down", true);
        Gamepad::press("Down", false);
    }
    rt4::theClient().padControls.frame(FRAME);
    rt4::theClient().padControls.frame(FRAME);
    expect(keys() == "DD", "two taps between frames are two");
    Gamepad::press("Up", true);
    for (int i = 0; i < 10; i++) rt4::theClient().padControls.frame(FRAME);
    expect(keys() == "U", "a press is one");
    for (int i = 0; i < 6; i++) rt4::theClient().padControls.frame(FRAME);
    expect(keys().size() >= 2, "and repeats when held");
    Gamepad::press("Up", false);
    Gamepad::move("left", 0, -1);
    rt4::theClient().padControls.frame(FRAME);
    Gamepad::move("left", 0, 0);
    Gamepad::press("A", true);
    Gamepad::press("A", false);
    Gamepad::press("B", true);
    Gamepad::press("B", false);
    rt4::theClient().padControls.frame(FRAME);
    expect(keys() == "DEB", "the stick, A and B");
    Gamepad::press("Menu", true);
    Gamepad::press("Menu", false);
    rt4::theClient().padControls.frame(FRAME);
    expect(!Overlay::isOpen(), "closed by Menu");
}

// Where the left stick walks to.
void padWalking() {
    using rt4::PadWalk;
    double e, n;
    PadWalk::onMap(0, 1, 0, e, n);
    expect(std::fabs(e) < 1e-9 && std::fabs(n - 1) < 1e-9, "up is north, facing north");
    PadWalk::onMap(0, 1, 512, e, n);
    expect(std::fabs(e + 1) < 1e-9 && std::fabs(n) < 1e-9, "up is west, facing west");
    PadWalk::onMap(1, 0, 512, e, n);
    expect(std::fabs(e) < 1e-9 && std::fabs(n - 1) < 1e-9, "and right is north");

    rt4::Grid<int> flags(104, 104);
    auto to = [&flags](double east, double north, int x, int y) {
        PadWalk::aim(flags, east, north, 6, x, y);
        return std::to_string(x) + "," + std::to_string(y);
    };
    expect(to(0, 1, 50, 50) == "50,56" && to(-1, -1, 50, 50) == "44,44" && to(1, 0.5, 50, 50) == "56,53", "open ground: straight there");
    expect(to(1, 0, 100, 50) == "103,50", "no further than the map");
    for (int x = 40; x < 60; x++) flags.at(x, 53) = 0x100;  // a row of scenery
    expect(to(0, 1, 50, 50) == "50,52" && to(0.1, 1, 50, 50) == "50,52", "straight at a wall: up to it");
    expect(to(1, 1, 50, 50) == "56,52", "at an angle: along it");
    expect(to(0, 1, 50, 52) == "50,52", "at the wall: nowhere");
    auto toDoor = [&flags](double east, double north) {
        int x = 50, y = 50;
        PadWalk::aim(flags, east, north, 6, x, y, [](int, int tileY, int, int dy) { return tileY == 52 && dy == 1; });
        return std::to_string(x) + "," + std::to_string(y);
    };
    expect(toDoor(0.5, 1) == "51,52" && toDoor(1, 1) == "56,52", "a door: up to it, unless only passing");
}

// Which of the things around is the one meant.
void padTargets() {
    using rt4::PadTargets;
    const double ahead = PadTargets::cost(0, 2, 0, 1), beside = PadTargets::cost(2, 0, 0, 1), behind = PadTargets::cost(0, -2, 0, 1);
    expect(ahead == 2 && ahead < beside && beside < behind, "ahead before beside before behind");
    expect(PadTargets::cost(0, -1, 0, 1) < PadTargets::cost(0, 5, 0, 1), "but close behind before far ahead");
    expect(PadTargets::cost(0, 0, 0, 1) == 0, "and underfoot first");
}

// The sky cursor's speed, and the controller's file.
void padSky() {
    using rt4::PadSky;
    expect(PadSky::glide(0, false, 1) == 0 && PadSky::glide(0.5, false, 1) < PadSky::glide(1, false, 1) / 2, "slow for a small push");
    expect(PadSky::glide(1, true, 1) < PadSky::glide(1, false, 1), "and over something to use");
    using rt4::PadSettings;
    PadSettings::Values v;
    expect(!v.sky && !rt4::theClient().padSettings.parse("").sky && !rt4::theClient().padSettings.parse("rubbish\n=\nleftStick=\n").sky, "direct unless chosen");
    v.sky = true;
    expect(rt4::theClient().padSettings.parse(rt4::theClient().padSettings.format(v)).sky, "and kept");
    v.queue = false;
    expect(rt4::theClient().padSettings.parse("").queue && !rt4::theClient().padSettings.parse(rt4::theClient().padSettings.format(v)).queue, "the queue is on unless turned off");
    expect(!PadSettings::Values().snap && !rt4::theClient().padSettings.parse("leftStick=sky\n").snap, "the cursor moves freely unless chosen");
    v.snap = true;
    expect(rt4::theClient().padSettings.parse(rt4::theClient().padSettings.format(v)).snap, "its snap is kept");
    v = PadSettings::Values();
    v.doors = false;
    expect(rt4::theClient().padSettings.parse("").doors && !rt4::theClient().padSettings.parse(rt4::theClient().padSettings.format(v)).doors && rt4::theClient().padSettings.parse(rt4::theClient().padSettings.format(v)).queue, "doors are opened unless turned off");
}

// When a queued action counts as finished, and where it is once another part of the map is loaded.
void padQueue() {
    using rt4::PadQueue;
    PadQueue::Judge j;
    expect(!j.done(false, 1.5) && !j.done(true, 5.0), "time for the server to begin it, and to do it");
    expect(!j.done(false, 0.9) && !j.done(true, 0.1) && !j.done(false, 0.9), "a short pause isn't the end");
    expect(j.done(false, 0.4), "a longer one is");
    PadQueue::Judge never;
    expect(!never.done(false, 1.7) && never.done(false, 0.2), "nor does it wait for what never begins");
    PadQueue::Entry e;
    e.key = (int64_t)1234 << 32 | (int64_t)2 << 29 | 50 | 60 << 7;
    e.x0 = 50; e.y0 = 60; e.x1 = 51; e.y1 = 61;
    e.originX = 3200; e.originY = 3200;
    expect(e.rebase(3216, 3192) && e.x0 == 34 && e.y0 == 68 && e.x1 == 35 && e.y1 == 69, "moves with the map");
    expect(e.key == ((int64_t)1234 << 32 | (int64_t)2 << 29 | 34 | 68 << 7), "and so does its key");
    expect(!e.rebase(3264, 3192), "gone when off it");
}

// Where the focus goes from one place in an interface.
void padFocus() {
    using rt4::PadFocus;
    using platform::Overlay;
    std::vector<PadFocus::Rect> r;
    for (int row = 0; row < 3; row++)  // an inventory
        for (int column = 0; column < 4; column++) r.push_back(PadFocus::Rect{column * 42, row * 36, column * 42 + 32, row * 36 + 32});
    r.push_back(PadFocus::Rect{300, 90, 340, 130});  // and a button well to the right
    expect(PadFocus::nearest(r, r[5], Overlay::LEFT) == 4 && PadFocus::nearest(r, r[5], Overlay::RIGHT) == 6, "beside");
    expect(PadFocus::nearest(r, r[5], Overlay::UP) == 1 && PadFocus::nearest(r, r[5], Overlay::DOWN) == 9, "above and below");
    expect(PadFocus::nearest(r, r[4], Overlay::LEFT) == -1 && PadFocus::nearest(r, r[1], Overlay::UP) == -1, "nothing further");
    expect(PadFocus::nearest(r, r[3], Overlay::RIGHT) == 12 && PadFocus::nearest(r, r[12], Overlay::LEFT) == 11, "across a gap, and back");
    r.erase(r.begin() + 9);
    expect(PadFocus::nearest(r, r[5], Overlay::DOWN) != -1, "past an empty place");

    const PadFocus::Rect item = {100, 100, 132, 132}, high = {100, 5, 132, 37}, bank = {50, 20, 500, 330}, talk = {0, 340, 510, 475}, all = {0, 0, 765, 503};
    expect(PadFocus::labelTop(item, nullptr, 17, 503) == 76 && PadFocus::labelTop(high, nullptr, 17, 503) == 44, "a label above, or below");
    expect(PadFocus::labelTop(item, &bank, 17, 503) == 337 && PadFocus::labelTop(item, &talk, 17, 503) == 316, "a label outside of the window");
    expect(PadFocus::labelTop(item, &all, 17, 503) == 76, "a label in a window without room around it");
}

// The keyboard's pages, the wheel's parts and the shortcuts' file.
void padTyping() {
    using rt4::PadKeys;
    int missing = 0;
    for (char c = 33; c < 127; c++) {
        bool found = c == '`';
        for (int i = 0; i < PadKeys::ROWS * PadKeys::COLUMNS * 3; i++)
            found = found || rt4::theClient().padKeys.key(i / PadKeys::COLUMNS % PadKeys::ROWS, i % PadKeys::COLUMNS, i / 40 == 1, i / 40 == 2) == c;
        if (!found) missing++;
    }
    expect(missing == 0, "every character can be typed");
    using rt4::PadWheel;
    expect(PadWheel::pick(0, 0, 14) == -1 && PadWheel::pick(0, 1, 14) == 0 && PadWheel::pick(-0.05, 1, 14) == 0, "the top of the wheel");
    expect(PadWheel::pick(1, 0, 4) == 1 && PadWheel::pick(0, -1, 4) == 2 && PadWheel::pick(-1, 0, 4) == 3, "and round it");
    using rt4::PadSettings;
    PadSettings::Values v;
    v.shortcuts[2].component = 9764864;
    v.shortcuts[2].item = 1265;
    const PadSettings::Values w = rt4::theClient().padSettings.parse(rt4::theClient().padSettings.format(v));
    expect(w.shortcuts[2].component == 9764864 && w.shortcuts[2].child == -1 && w.shortcuts[2].item == 1265 && w.shortcuts[0].component == -1, "a shortcut is kept");
}

void padSetup() {
    using platform::Gamepad;
    using rt4::PadSettings;
    PadSettings::Values v;
    v.cameraSpeed = 150;
    v.deadZone = 30;
    v.invertTilt = true;
    v.vibration = false;
    PadSettings::stepButton(v, Gamepad::A, 1);
    expect(v.buttons[Gamepad::A] == Gamepad::B && v.buttons[Gamepad::B] == Gamepad::A, "two buttons trade places");
    PadSettings::stepButton(v, Gamepad::VIEW, 1);
    expect(v.buttons[Gamepad::VIEW] == Gamepad::LS && v.buttons[Gamepad::MENU] == Gamepad::MENU, "past Menu, which stays");
    const PadSettings::Values w = rt4::theClient().padSettings.parse(rt4::theClient().padSettings.format(v));
    expect(w.cameraSpeed == 150 && w.deadZone == 30 && w.invertTilt && !w.vibration && std::equal(v.buttons, v.buttons + Gamepad::BUTTONS, w.buttons), "the setup is kept");
    const PadSettings::Values bad = rt4::theClient().padSettings.parse("cameraSpeed=9999\ndeadZone=x\nbuttons=0,0,2,3,4,5,6,7,8,9,10,11,12,13,14,15\n");
    expect(bad.cameraSpeed == 100 && bad.deadZone == 20 && bad.buttons[1] == 1, "and what is wrong is as usual");
    Gamepad::Button b;
    while (Gamepad::next(b)) {}
    Gamepad::assign(v.buttons);
    Gamepad::press("B", true);
    expect(Gamepad::next(b) && b == Gamepad::A && Gamepad::held(Gamepad::A) && std::string(Gamepad::nameOf(Gamepad::A)) == "B", "B does what A did, and is named for it");
    Gamepad::nameLikePlayStation(true);
    expect(std::string(Gamepad::nameOf(Gamepad::A)) == "Circle" && std::string(Gamepad::nameOf(Gamepad::RT)) == "R2", "or as on a PlayStation's");
    Gamepad::nameLikePlayStation(false);
    Gamepad::press("B", false);
    Gamepad::assign(PadSettings::Values().buttons);
    Gamepad::deadZone(0.5f);
    expect(Gamepad::shape(0.45f, 0).x == 0.0f, "a larger dead zone");
    Gamepad::deadZone(0.2f);
    expect(Gamepad::shape(0.45f, 0).x > 0.0f, "and the usual one");
}

void serverList() {
    using rt4::ServerList;
    ServerList::Server s;
    expect(ServerList::parse(" Home ", " 192.168.1.5 ", "43595", s) && s.name == "Home" && s.toString() == "192.168.1.5:43595", "a server");
    expect(ServerList::parse("", "play.example.org:43600", "43595", s) && s.name == "play.example.org" && s.port == 43600, "a port with the address");
    expect(!ServerList::parse("a", "", "43595", s) && !ServerList::parse("a", "host", "", s) && !ServerList::parse("a", "host", "65536", s)
               && !ServerList::parse("a", "host", "1", s) && !ServerList::parse("a", "http://host", "43595", s) && !ServerList::parse("a", "ho st", "43595", s),
           "not servers");
    std::vector<ServerList::Server> servers;
    int chosen = 7;
    ServerList::parseFile("# note\r\n\r\nhost.one:43595 First one\r\nnonsense: x\r\n* 10.0.0.2:43644\r\nhost.three Third", servers, chosen);
    expect(servers.size() == 3 && chosen == 1 && servers[0].name == "First one" && servers[1].name == "10.0.0.2" && servers[1].port == 43644
               && servers[2].port == 43595, "the servers' file");
    std::vector<ServerList::Server> again;
    ServerList::parseFile(ServerList::format(servers, chosen), again, chosen);
    expect(again.size() == 3 && chosen == 1 && again[0].name == "First one" && again[2].toString() == "host.three:43595", "written and read back");
    ServerList::parseFile("", again, chosen);
    expect(again.empty() && chosen == ServerList::DEFAULT, "an empty one");

    // On the public servers nothing is done for the player, whatever is set.
    for (const char* host : {"2009scape.org", "play.2009scape.org", "test.2009scape.org", "PLAY.2009Scape.ORG", "play.2009scape.org.", " play.2009scape.org "})
        expect(rt4::PublicServer::isName(host), std::string("public: ") + host);
    for (const char* host : {"", "127.0.0.1", "my2009scape.org", "2009scape.org.example.com", "2009scape.com", "org"})
        expect(!rt4::PublicServer::isName(host), std::string("not public: ") + host);
    using rt4::Client;
    using rt4::GlobalJsonConfig;
    using rt4::Owned;
    using rt4::makeOwned;
    using rt4::PadSettings;
    const auto game = rt4::theClient().gameServer, list = rt4::theClient().worldListServer;
    Owned<GlobalJsonConfig> config = std::move(rt4::theClient().jsonConfig);
    const auto isAutomatic = [] { return rt4::theClient().padSettings.opensDoors() || rt4::theClient().padSettings.queuesActions(); };
    rt4::theClient().jsonConfig = nullptr;
    rt4::theClient().padSettings.now() = PadSettings::Values();
    rt4::theClient().gameServer.host = rt4::theClient().worldListServer.host = "127.0.0.1";
    expect(rt4::theClient().padSettings.opensDoors() && rt4::theClient().padSettings.queuesActions(), "both on another server");
    rt4::theClient().padSettings.now().doors = false;
    expect(!rt4::theClient().padSettings.opensDoors() && rt4::theClient().padSettings.queuesActions(), "each has its setting");
    rt4::theClient().padSettings.now().doors = true;
    rt4::theClient().padSettings.now().queue = false;
    expect(rt4::theClient().padSettings.opensDoors() && !rt4::theClient().padSettings.queuesActions(), "and the other");
    rt4::theClient().padSettings.now().queue = true;
    rt4::theClient().gameServer.host = "play.2009scape.org";
    expect(!isAutomatic() && rt4::theClient().padSettings.now().doors && rt4::theClient().padSettings.now().queue, "neither on the public one, and the settings stay");
    rt4::theClient().portMenuPages.page = rt4::PortMenuPages::GAMEPAD;
    for (const auto& row : rt4::theClient().portMenuPages.rows())
        if (row.label == "Open doors" || row.label == "Action queue") expect(row.value == "Off on this server" && !row.isUsable, row.label + " in the menu");
    rt4::theClient().gameServer.host = "10.0.0.1";
    rt4::theClient().worldListServer.host = "play.2009scape.org";
    expect(!isAutomatic(), "nor on a world from its list");
    rt4::theClient().worldListServer.host = "127.0.0.1";
    rt4::theClient().jsonConfig = makeOwned<GlobalJsonConfig>();
    rt4::theClient().jsonConfig->ip_management = "test.2009scape.org";
    expect(!isAutomatic(), "nor if config.json names it");
    rt4::theClient().jsonConfig = nullptr;

    // By number, too: it is looked up
    struct Names : platform::Network {
        std::map<std::string, std::vector<std::string>> of;
        std::vector<std::function<void()>> jobs;
        void start(const std::function<void()>& job) override { jobs.push_back(job); }
        std::vector<std::string> addresses(const std::string& host) override { return of[host]; }
        void run() {
            const std::vector<std::function<void()>> all = std::move(jobs);
            jobs.clear();
            for (const auto& job : all) job();
        }
    } names;
    platform::Network* const internet = platform::network;
    platform::network = &names;
    using rt4::PublicServer;
    rt4::theClient().publicServer.forget();
    names.of = {{"play.2009scape.org", {"203.0.113.7"}}, {"203.0.113.7", {"203.0.113.7"}}, {"203.0.113.8", {"203.0.113.8"}}, {"alias.example", {"203.0.113.7"}},
                {"104.167.241.85", {"104.167.241.85"}}};
    rt4::theClient().gameServer.host = "203.0.113.7";
    expect(!isAutomatic() && names.jobs.size() == 1, "off while an address is looked up, once");
    names.run();
    expect(!isAutomatic() && names.jobs.empty(), "and by their number");
    const auto known = [&](const char* host) {
        rt4::theClient().publicServer.is(host);
        names.run();
        return rt4::theClient().publicServer.is(host);
    };
    expect(known("alias.example"), "and by another name for it");
    expect(known("104.167.241.85"), "and by one they had");
    expect(!known("203.0.113.8"), "another number isn't theirs");
    rt4::theClient().gameServer.host = "203.0.113.8";
    expect(rt4::theClient().padSettings.opensDoors() && rt4::theClient().padSettings.queuesActions(), "and has both");
    expect(known("nowhere.example"), "one that isn't found may be");
    names.of.erase("play.2009scape.org");
    rt4::theClient().publicServer.forget();
    expect(known("203.0.113.8"), "as any may when theirs isn't");
    for (const char* host : {"127.0.0.1", "localhost", "10.1.2.3", "192.168.1.5", "172.16.0.1", "172.31.9.9"}) expect(!rt4::theClient().publicServer.is(host), std::string("at home: ") + host);
    expect(names.jobs.empty(), "without looking");
    for (const char* host : {"172.32.0.1", "11.0.0.1", "192.169.1.1", "127.0.0.1.example", "10.0.0"}) expect(!PublicServer::isLocal(host), std::string("not at home: ") + host);
    rt4::theClient().publicServer.forget();
    platform::network = internet;
    rt4::theClient().jsonConfig = std::move(config);
    rt4::theClient().gameServer = game;
    rt4::theClient().worldListServer = list;
}

void portPreferences() {
    using rt4::Preferences;
    expect(rt4::theClient().preferences.encode().data.length() == 34, "Java's preferences file");
    rt4::theClient().preferences.smaa = 2;
    expect(rt4::theClient().preferences.encode().data.length() == 35, "with SMAA");
    rt4::theClient().preferences.smaa = -1;
    rt4::theClient().preferences.frameLimit = 144;
    rt4::theClient().preferences.windowWidth = 1600;
    rt4::theClient().preferences.windowHeight = 900;
    rt4::Buffer file = rt4::theClient().preferences.encode();
    rt4::theClient().preferences.frameLimit = rt4::theClient().preferences.windowWidth = rt4::theClient().preferences.windowHeight = 0;
    expect(file.data.length() == 41 && file.offset == 41, "with the port menu's");
    decodeAgain(file.data);
    expect(rt4::theClient().preferences.smaa == -1 && rt4::theClient().preferences.frameLimit == 144 && rt4::theClient().preferences.windowWidth == 1600 && rt4::theClient().preferences.windowHeight == 900,
           "the port menu's settings read back");
    expect(rt4::theClient().preferences.textureDetail == 1, "no texture detail in that file");
    rt4::theClient().preferences.textureDetail = 4;
    file = rt4::theClient().preferences.encode();
    rt4::theClient().preferences.textureDetail = 1;
    expect(file.data.length() == 42 && file.offset == 42, "with texture detail");
    decodeAgain(file.data);
    expect(rt4::theClient().preferences.textureDetail == 4 && rt4::theClient().preferences.frameLimit == 144, "texture detail read back");
    file.data[41] = 9;
    decodeAgain(file.data);
    expect(rt4::theClient().preferences.textureDetail == 1, "an unknown texture detail is the original");
    rt4::theClient().preferences.sdScaling = false;
    file = rt4::theClient().preferences.encode();
    rt4::theClient().preferences.sdScaling = true;
    decodeAgain(file.data);
    expect(file.data.length() == 43 && file.offset == 43 && !rt4::theClient().preferences.sdScaling, "the SD picture's size read back");
    rt4::theClient().preferences.sdScaling = true;
    rt4::theClient().preferences.textureDetail = 1;
    file = rt4::theClient().preferences.encode(43);
    rt4::theClient().preferences.sdScaling = false;
    rt4::theClient().preferences.textureDetail = 4;
    decodeAgain(file.data);
    expect(file.data.length() == 43 && rt4::theClient().preferences.sdScaling && rt4::theClient().preferences.textureDetail == 1, "back to the defaults over a longer file");
    expect(rt4::theClient().preferences.encode(34).data.length() == 41 && rt4::theClient().preferences.encode(42).data.length() == 42, "no shorter than the file");
    rt4::theClient().preferences.frameLimit = rt4::theClient().preferences.windowWidth = rt4::theClient().preferences.windowHeight = 0;
}

// Every key gives the number that the original client had for it.
void keys() {
    const std::string typed = "abcdefghijklmnopqrstuvwxyz0123456789-=`[];'#,./\\ ";
    const int numbers[] = {48, 68, 66, 50, 34, 51, 52, 53, 39, 54, 55, 56, 70, 69, 40, 41, 32, 35, 49, 36, 38, 67, 33, 65, 37, 64,
                           25, 16, 17, 18, 19, 20, 21, 22, 23, 24, 26, 27, 28, 42, 43, 57, 58, 59, 71, 72, 73, 74, 83};
    bool same = typed.size() == sizeof numbers / sizeof *numbers;
    for (size_t i = 0; same && i < typed.size(); i++) same = platform::gameKey(typed[i]) == numbers[i];
    expect(same, "the keys that are typed");
    expect(platform::gameKey(SDLK_F1) == 1 && platform::gameKey(SDLK_F12) == 12 && platform::gameKey(SDLK_ESCAPE) == 13 && platform::gameKey(SDLK_RSHIFT) == 81
               && platform::gameKey(SDLK_LCTRL) == 82 && platform::gameKey(SDLK_KP_ENTER) == 84 && platform::gameKey(SDLK_LEFT) == 96 && platform::gameKey(SDLK_DOWN) == 99
               && platform::gameKey(SDLK_PAGEDOWN) == 105 && platform::gameKey(SDLK_KP_DIVIDE) == 90,
           "and the others");
    expect(platform::gameKey(SDLK_KP_5) == -1 && platform::gameKey(SDLK_CAPSLOCK) == -1, "but not those it doesn't know");
}

struct Told : platform::WindowListener {
    std::string all;
    void add(const std::string& what) { all += (all.empty() ? "" : " ") + what; }
    static std::string at(int x, int y) { return std::to_string(x) + "," + std::to_string(y); }
    void closing() override { add("closing"); }
    void focusChanged(bool hasFocus) override { add(hasFocus ? "focus" : "nofocus"); }
    void uncovered() override { add("uncovered"); }
    void keyPressed(int key) override { add("+" + std::to_string(key)); }
    void keyReleased(int key) override { add("-" + std::to_string(key)); }
    void typed(int c) override { add("typed" + std::to_string(c)); }
    void mouseMoved(int x, int y) override { add("at" + at(x, y)); }
    void mouseLeft() override { add("left"); }
    void mousePressed(int x, int y, bool isRight) override { add((isRight ? "right" : "press") + at(x, y)); }
    void mouseReleased() override { add("up"); }
    void wheelTurned(int by) override { add("wheel" + std::to_string(by)); }
    std::string take() {
        std::string was;
        was.swap(all);
        return was;
    }
};

void windowInput() {
    Told told;
    platform::setWindowListener(&told);
    platform::Window window;
    window.setSize(400, 300);
    window.show();
    const Uint32 id = SDL_GetWindowID(window.state()->window);
    const auto move = [&](int x, int y, Uint32 buttons) {
        SDL_Event e = {};
        e.type = SDL_MOUSEMOTION;
        e.motion.windowID = id;
        e.motion.state = buttons;
        e.motion.x = x;
        e.motion.y = y;
        platform::handleEvent(e);
    };
    const auto button = [&](int x, int y, Uint8 which, bool isDown) {
        SDL_Event e = {};
        e.type = isDown ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
        e.button.windowID = id;
        e.button.button = which;
        e.button.x = x;
        e.button.y = y;
        platform::handleEvent(e);
    };
    const auto key = [&](SDL_Keycode code, bool isDown) {
        SDL_Event e = {};
        e.type = isDown ? SDL_KEYDOWN : SDL_KEYUP;
        e.key.windowID = id;
        e.key.keysym.sym = code;
        platform::handleEvent(e);
    };
    const auto happen = [&](Uint8 what) {
        SDL_Event e = {};
        e.type = SDL_WINDOWEVENT;
        e.window.windowID = id;
        e.window.event = what;
        platform::handleEvent(e);
    };
    told.take();
    move(100, 100, 0);
    key(SDLK_a, true);
    expect(told.take().empty(), "no input without a canvas");
    happen(SDL_WINDOWEVENT_CLOSE);
    expect(told.take() == "closing", "but it can be closed");

    window.setCanvas({50, 20, 200, 100});
    move(100, 100, 0);
    expect(told.take() == "at50,80", "a place on the canvas");
    move(10, 10, 0);
    move(12, 10, 0);
    expect(told.take() == "left", "out of the canvas");
    move(60, 30, 0);
    told.take();
    button(60, 30, SDL_BUTTON_LEFT, true);
    move(300, 200, SDL_BUTTON_LMASK);
    button(300, 200, SDL_BUTTON_LEFT, false);
    expect(told.take() == "press10,10 left at250,180 up", "a button held out of the canvas");
    button(10, 10, SDL_BUTTON_LEFT, true);
    button(10, 10, SDL_BUTTON_LEFT, false);
    expect(told.take().empty(), "a click beside the canvas");
    button(60, 30, SDL_BUTTON_RIGHT, true);
    button(60, 30, SDL_BUTTON_RIGHT, false);
    expect(told.take() == "right10,10 up", "the right button");
    button(60, 30, SDL_BUTTON_MIDDLE, true);
    expect(told.take().empty(), "the middle one isn't the game's");
    button(60, 30, SDL_BUTTON_MIDDLE, false);
    told.take();
    button(60, 30, SDL_BUTTON_LEFT, true);
    window.removeCanvas();
    window.setCanvas({0, 0, 400, 300});
    told.take();
    move(70, 30, SDL_BUTTON_LMASK);
    button(70, 30, SDL_BUTTON_LEFT, false);
    expect(told.take() == "at70,30", "a button held on the canvas before");

    key(SDLK_a, true);
    key(SDLK_a, false);
    key(SDLK_RETURN, true);
    key(SDLK_KP_5, true);
    expect(told.take() == "+48 -48 +84 typed10 +-1", "keys");
    SDL_Event text = {};
    text.type = SDL_TEXTINPUT;
    text.text.windowID = id;
    std::strcpy(text.text.text, "a\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80");
    platform::handleEvent(text);
    expect(told.take() == "typed97 typed233 typed8364 typed55357 typed56832", "text");
    happen(SDL_WINDOWEVENT_FOCUS_LOST);
    happen(SDL_WINDOWEVENT_FOCUS_GAINED);
    happen(SDL_WINDOWEVENT_EXPOSED);
    expect(told.take() == "nofocus focus uncovered", "what happens to the window");
    platform::setWindowListener(nullptr);
}

void windowPixels() {
    platform::Window window;
    window.setSize(8, 6);
    window.setCanvas({2, 1, 4, 3});
    std::vector<int> picture(5 * 5);
    for (int i = 0; i < 25; i++) picture[(size_t)i] = i + 1;
    window.fill({0, 0, 100, 1}, 0xFF000050);
    window.drawOnCanvas(picture.data(), 5, 5, {1, 1, 9, 9});
    window.fillOnCanvas({-3, 2, 4, 9}, 0x60);
    std::string rows;
    for (int y = 0; y < 6; y++) {
        for (int x = 0; x < 8; x++) rows += std::to_string(window.state()->pixels[(size_t)y * 8 + x]) + (x == 7 ? "/" : " ");
    }
    expect(rows == "80 80 80 80 80 80 80 80/0 0 0 0 0 0 0 0/0 0 0 7 8 9 0 0/0 0 96 12 13 14 0 0/0 0 0 0 0 0 0 0/0 0 0 0 0 0 0 0/", "pixels stay in the canvas and in the window");
}

int run() {
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    if (!platform::init()) {
        std::printf("FAIL platform::init: %s\n", SDL_GetError());
        return 1;
    }

    // FullScreen: the display's modes, as AWT gives them (width, height, bits, refresh)
    const std::vector<platform::DisplayModeInfo> modes = platform::displayModes();
    expect(!modes.empty(), "modes: " + std::to_string(modes.size()));
    for (const platform::DisplayModeInfo& mode : modes) std::printf("     mode %dx%d %d bits %d Hz\n", mode.width, mode.height, mode.bitDepth, mode.refreshRate);
    platform::DisplayModeInfo before;
    expect(platform::currentDisplayMode(before), "current mode " + std::to_string(before.width) + "x" + std::to_string(before.height));

    // a frame, made full screen in the first mode
    if (!modes.empty()) {
        std::unique_ptr<platform::Window> window = rt4::theClient().fullScreen.enter(modes[0].width, modes[0].height);
        expect(window != nullptr && rt4::theClient().fullScreen.isOn(), "enter gives a window");
        // DisplayMode::setWindowMode lays the canvas out by the window's size right after
        const platform::Window::Size size = window->size();
        expect(size.width == modes[0].width && size.height == modes[0].height, "the window takes the mode's size: " + std::to_string(size.width) + "x" + std::to_string(size.height));
        rt4::theClient().fullScreen.leave(window);  // waits until the display has returned to the previous mode
        expect(!rt4::theClient().fullScreen.isOn(), "leave returns to the previous mode");
        expect(rt4::theClient().fullScreen.enter(123, 45) == nullptr && !rt4::theClient().fullScreen.isOn(), "a size the display doesn't have is refused");
        platform::DisplayModeInfo after;
        expect(platform::currentDisplayMode(after) && after.width == before.width && after.height == before.height, "the display is back in its mode");
    }

    // cursors: one of its own, then the usual one, then a blank one that hides the pointer
    Array<int> pixels(4 * 4);
    for (int i = 0; i < pixels.length(); i++) pixels[i] = (i & 1) ? (int)0xFFFF0000 : 0;
    platform::setCursor(pixels.data(), 4, 4, 1, 2);
    platform::setUsualCursor();
    platform::setCursor(Array<int>(1).data(), 1, 1, 0, 0);
    platform::setUsualCursor();
    expect(true, "cursors");
    keys();
    windowInput();
    windowPixels();
    overlay();
    portPreferences();
    serverList();
    scaling();
    hudScale();
    tweening();
    midiOutput();
    cameraLetters();
    packedSamples();
    renderDistance();
    consoleProfile();
    memoryUse();
    menuPages();
    smoothMotion();
    gamepad();
    padWalking();
    padTargets();
    padSky();
    padQueue();
    loops();
    padFocus();
    padTyping();
    padSetup();

    std::printf("%s\n", failures == 0 ? "PASS" : "FAILED");
    return failures == 0 ? 0 : 1;
}

} // namespace

int main() {
    int code;
    try {
        rt4::setUpClient();
        code = run();
    } catch (const std::exception& t) {
        std::printf("FATAL: %s\n", t.what());
        code = 1;
    }
    // Leave as the client does (platform::exit): a JVM runs no static destructors
    std::fflush(stdout);
    rt4::quickExit(code);
}
