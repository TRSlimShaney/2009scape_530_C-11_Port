#include "audio/Song.h"

#include <algorithm>
#include <cstdint>
#include <vector>

#include "core/Errors.h"
#include "audio/MidiDecoder.h"
#include "cache/Js5.h"
#include "core/Buffer.h"

namespace rt4 {

namespace {

// Events, as they are packed: the low four bits. For notes and controllers the four bits above tell
// how the channel changes.
enum Event { NOTE_ON, NOTE_OFF, CONTROLLER, PITCH_WHEEL, CHANNEL_PRESSURE, KEY_PRESSURE, PROGRAM, END_OF_TRACK, EVENTS, TEMPO = 23 };

// The data bytes are kept apart by what they mean, in this order.
enum Kind {
    SWITCHES, KEY_PRESSURES, CHANNEL_PRESSURES, PITCH_WHEEL_HIGH, MODULATION_HIGH, VOLUME_HIGH, PAN_HIGH, KEYS, ON_VELOCITIES,
    OTHER_CONTROLLERS, OFF_VELOCITIES, MODULATION_LOW, VOLUME_LOW, PAN_LOW, BANKS_AND_PROGRAMS, PITCH_WHEEL_LOW,
    PARAMETER_HIGH, PARAMETER_LOW, REGISTERED_PARAMETER_HIGH, REGISTERED_PARAMETER_LOW, TEMPOS, KINDS
};

Kind kindOf(int controller) {
    switch (controller) {
    case 0:
    case 32: return BANKS_AND_PROGRAMS;
    case 1: return MODULATION_HIGH;
    case 33: return MODULATION_LOW;
    case 7: return VOLUME_HIGH;
    case 39: return VOLUME_LOW;
    case 10: return PAN_HIGH;
    case 42: return PAN_LOW;
    case 99: return PARAMETER_HIGH;
    case 98: return PARAMETER_LOW;
    case 101: return REGISTERED_PARAMETER_HIGH;
    case 100: return REGISTERED_PARAMETER_LOW;
    case 64:
    case 65:
    case 120:
    case 121:
    case 123: return SWITCHES;
    default: return OTHER_CONTROLLERS;
    }
}

class MidiWriter {
public:
    std::vector<int8_t> bytes;

    void p1(int value) { bytes.push_back((int8_t)value); }
    void p2(int value) {
        p1(value >> 8);
        p1(value);
    }
    void p4(int value) {
        p2(value >> 16);
        p2(value);
    }
    void pVarInt(int value) {
        for (int shift = 28; shift > 0; shift -= 7) {
            if (((uint32_t)value >> shift) != 0) p1(value >> shift | 0x80);
        }
        p1(value & 0x7F);
    }
    // Puts a number where four bytes were kept free.
    void p4At(size_t position, int value) {
        for (int i = 0; i < 4; i++) bytes[position + i] = (int8_t)(value >> (24 - 8 * i));
    }
};

} // namespace

Song::Song(Buffer& in) {
    in.offset = in.data.length() - 3;
    const int tracks = in.g1();
    const int division = in.g2();
    if (tracks == 0 || division == 0 || division > 2147) throw Error("Bad song");  // (times a million fits)

    // The packed file starts with all the events, then come all the times, then the controllers' numbers.
    in.offset = 0;
    int counts[EVENTS] = {};
    int tempos = 0, total = 0;
    for (int track = 0; track < tracks; total++) {
        const int event = in.g1();
        if (event == TEMPO) {
            tempos++;
            continue;
        }
        const int type = event == END_OF_TRACK ? event : event & 0xF;
        if (type > END_OF_TRACK || (type == END_OF_TRACK && event != END_OF_TRACK)) throw Error();
        counts[type]++;
        if (type == END_OF_TRACK) track++;
    }
    int eventPosition = 0;
    const int timePosition = in.offset;
    int64_t ticks = 0;
    for (int i = 0; i < total; i++) {
        const int wait = in.gVarInt();
        ticks += wait;
        if (wait < 0 || ticks > INT32_MAX) throw Error("Bad time in a song");
    }
    int controllerPosition = in.offset;

    int sizes[KINDS] = {};
    int controller = 0;
    for (int i = 0; i < counts[CONTROLLER]; i++) {
        controller = (controller + in.g1()) & 0x7F;
        sizes[kindOf(controller)]++;
    }
    sizes[KEY_PRESSURES] = counts[KEY_PRESSURE];
    sizes[CHANNEL_PRESSURES] = counts[CHANNEL_PRESSURE];
    sizes[PITCH_WHEEL_HIGH] = sizes[PITCH_WHEEL_LOW] = counts[PITCH_WHEEL];
    sizes[KEYS] = counts[NOTE_ON] + counts[NOTE_OFF] + counts[KEY_PRESSURE];
    sizes[ON_VELOCITIES] = counts[NOTE_ON];
    sizes[OFF_VELOCITIES] = counts[NOTE_OFF];
    sizes[BANKS_AND_PROGRAMS] += counts[PROGRAM];
    sizes[TEMPOS] = tempos * 3;
    int positions[KINDS];
    int position = in.offset;
    for (int kind = 0; kind < KINDS; kind++) {
        positions[kind] = position;
        position += sizes[kind];
    }
    const auto next = [&](Kind kind) { return (int)in.data.at(positions[kind]++); };

    MidiWriter out;
    out.p4(0x4D546864);  // "MThd"
    out.p4(6);
    out.p2(tracks > 1 ? 1 : 0);
    out.p2(tracks);
    out.p2(division);
    in.offset = timePosition;
    // Most values are packed as the difference to the last one of their kind.
    int channel = 0, key = 0, onVelocity = 0, offVelocity = 0, pitchWheel = 0, channelPressure = 0, keyPressure = 0;
    int values[128] = {};
    controller = 0;
    for (int track = 0; track < tracks; track++) {
        out.p4(0x4D54726B);  // "MTrk"
        out.p4(0);
        const size_t start = out.bytes.size();
        int previous = -1;
        while (true) {
            out.pVarInt(in.gVarInt());
            const int event = in.at(eventPosition++);
            // An event of the same type and channel as the last one leaves out its status byte.
            const bool withStatus = event != previous;
            previous = event & 0xF;
            const auto status = [&](int value) {
                if (withStatus) out.p1(value);
            };
            if (event == END_OF_TRACK) {
                status(0xFF);
                out.p1(0x2F);
                out.p1(0);
                break;
            }
            if (event == TEMPO) {
                status(0xFF);
                out.p1(0x51);
                out.p1(3);
                for (int i = 0; i < 3; i++) out.p1(next(TEMPOS));
                continue;
            }
            channel ^= event >> 4;
            switch (event & 0xF) {
            case NOTE_ON:
                status(0x90 + channel);
                out.p1((key += next(KEYS)) & 0x7F);
                out.p1((onVelocity += next(ON_VELOCITIES)) & 0x7F);
                break;
            case NOTE_OFF:
                status(0x80 + channel);
                out.p1((key += next(KEYS)) & 0x7F);
                out.p1((offVelocity += next(OFF_VELOCITIES)) & 0x7F);
                break;
            case CONTROLLER:
                status(0xB0 + channel);
                controller = (controller + in.at(controllerPosition++)) & 0x7F;
                out.p1(controller);
                out.p1((values[controller] += next(kindOf(controller))) & 0x7F);
                break;
            case PITCH_WHEEL:
                status(0xE0 + channel);
                pitchWheel += next(PITCH_WHEEL_LOW);
                pitchWheel += next(PITCH_WHEEL_HIGH) * 128;
                out.p1(pitchWheel & 0x7F);
                out.p1((pitchWheel >> 7) & 0x7F);
                break;
            case CHANNEL_PRESSURE:
                status(0xD0 + channel);
                out.p1((channelPressure += next(CHANNEL_PRESSURES)) & 0x7F);
                break;
            case KEY_PRESSURE:
                status(0xA0 + channel);
                out.p1((key += next(KEYS)) & 0x7F);
                out.p1((keyPressure += next(KEY_PRESSURES)) & 0x7F);
                break;
            case PROGRAM:
                status(0xC0 + channel);
                out.p1(next(BANKS_AND_PROGRAMS));
                break;
            }
        }
        out.p4At(start - 4, (int)(out.bytes.size() - start));
    }
    midiBytes = Array<int8_t>((int)out.bytes.size());
    std::copy(out.bytes.begin(), out.bytes.end(), midiBytes.begin());
}

Owned<Song> Song::create(Js5& archive, int group, int file) {
    const Array<int8_t> bytes = archive.fetchFile(group, file);
    if (bytes == nullptr) return nullptr;
    Buffer packed(bytes);
    return makeOwned<Song>(packed);
}

const std::map<int, std::array<bool, 128>>& Song::getPrograms() {
    if (!programs_.empty()) return programs_;
    int banks[16] = {}, programs[16] = {};
    banks[9] = programs[9] = 128;
    MidiDecoder decoder;
    decoder.open(midiBytes);
    while (!decoder.allTracksEnded()) {
        const int event = decoder.readEvent(decoder.getNextTrack());
        const int channel = event & 0xF, first = (event >> 8) & 0x7F, second = (event >> 16) & 0x7F;
        switch (event & 0xF0) {
        case 0xB0:
            if (first == 0) banks[channel] = (banks[channel] & ~0x1FC000) | second << 14;
            if (first == 32) banks[channel] = (banks[channel] & ~0x3F80) | second << 7;
            break;
        case 0xC0: programs[channel] = banks[channel] + first; break;
        case 0x90:
            if (second > 0) {
                const auto entry = programs_.emplace(programs[channel], std::array<bool, 128>()).first;
                entry->second.at(first) = true;
            }
            break;
        }
    }
    return programs_;
}

} // namespace rt4
