// rt4/Song.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/Song.h"

#include "rt4/Buffer.h"
#include "rt4/ByteArrayNode.h"
#include "rt4/HashTable.h"
#include "rt4/Js5.h"
#include "rt4/MidiDecoder.h"
#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Song ------------------------------------------------------------------

// client!rf.<init> (Lclient!wa;)V
Song::Song(jvm::Ref<Buffer> in) {
    in->offset = in->data.length() - 3;
    jint tracks = in->g1();
    jint division = in->g2();
    jint midiLen = tracks * 10 + 14;
    in->offset = 0;
    jint tempoChanges = 0;
    jint controllerEvents = 0;
    jint noteOnEvents = 0;
    jint noteOffEvents = 0;
    jint pitchWheelEvents = 0;
    jint channelPressureEvents = 0;
    jint keyPressureEvents = 0;
    jint bankSelectEvents = 0;
    jint deltaTimePos = 0;
    jint status = 0;
    jint statusAndChannel = 0;
    for (deltaTimePos = 0; deltaTimePos < tracks; deltaTimePos++) {
        status = -1;
        while (true) {
            statusAndChannel = in->g1();
            if (statusAndChannel != status) {
                midiLen++;
            }
            status = statusAndChannel & 0xF;
            if (statusAndChannel == 7) {
                break;
            }
            if (statusAndChannel == 23) {
                tempoChanges++;
            } else if (status == 0) {
                noteOnEvents++;
            } else if (status == 1) {
                noteOffEvents++;
            } else if (status == 2) {
                controllerEvents++;
            } else if (status == 3) {
                pitchWheelEvents++;
            } else if (status == 4) {
                channelPressureEvents++;
            } else if (status == 5) {
                keyPressureEvents++;
            } else if (status == 6) {
                bankSelectEvents++;
            } else {
                throw jvm::RuntimeException();
            }
        }
    }
    midiLen += tempoChanges * 5;
    midiLen += (noteOnEvents + noteOffEvents + controllerEvents + pitchWheelEvents + keyPressureEvents) * 2;
    midiLen += channelPressureEvents + bankSelectEvents;
    deltaTimePos = in->offset;
    status = tracks + tempoChanges + controllerEvents + noteOnEvents + noteOffEvents + pitchWheelEvents + channelPressureEvents + keyPressureEvents + bankSelectEvents;
    for (statusAndChannel = 0; statusAndChannel < status; statusAndChannel++) {
        in->gVarInt();
    }
    midiLen += in->offset - deltaTimePos;
    statusAndChannel = in->offset;
    jint modulationWheelMsbEvents = 0;
    jint modulationWheelLsbEvents = 0;
    jint channelVolumeMsbEvents = 0;
    jint channelVolumeLsbEvents = 0;
    jint panMsbEvents = 0;
    jint panLsbEvents = 0;
    jint nonRegisteredMsbEvents = 0;
    jint nonRegisteredLsbEvents = 0;
    jint registeredMsbEvents = 0;
    jint registeredLsbEvents = 0;
    jint otherKnownControllerEvents = 0;
    jint unknownControllerEvents = 0;
    jint controller = 0;
    jint i = 0;
    for (i = 0; i < controllerEvents; i++) {
        controller = (controller + in->g1()) & 0x7F;
        if ((controller == 0) || (controller == 32)) {
            bankSelectEvents++;
        } else if (controller == 1) {
            modulationWheelMsbEvents++;
        } else if (controller == 33) {
            modulationWheelLsbEvents++;
        } else if (controller == 7) {
            channelVolumeMsbEvents++;
        } else if (controller == 39) {
            channelVolumeLsbEvents++;
        } else if (controller == 10) {
            panMsbEvents++;
        } else if (controller == 42) {
            panLsbEvents++;
        } else if (controller == 99) {
            nonRegisteredMsbEvents++;
        } else if (controller == 98) {
            nonRegisteredLsbEvents++;
        } else if (controller == 101) {
            registeredMsbEvents++;
        } else if (controller == 100) {
            registeredLsbEvents++;
        } else if ((controller == 64) || (controller == 65) || (controller == 120) || (controller == 121) || (controller == 123)) {
            otherKnownControllerEvents++;
        } else {
            unknownControllerEvents++;
        }
    }
    i = 0;
    jint otherKnownControllerPos = in->offset;
    in->offset += otherKnownControllerEvents;
    jint keyPressurePos = in->offset;
    in->offset += keyPressureEvents;
    jint channelPressurePos = in->offset;
    in->offset += channelPressureEvents;
    jint pitchWheelMsbPos = in->offset;
    in->offset += pitchWheelEvents;
    jint modulationWheelMsbPos = in->offset;
    in->offset += modulationWheelMsbEvents;
    jint channelVolumeMsbPos = in->offset;
    in->offset += channelVolumeMsbEvents;
    jint panMsbPos = in->offset;
    in->offset += panMsbEvents;
    jint keyPos = in->offset;
    in->offset += noteOnEvents + noteOffEvents + keyPressureEvents;
    jint onVelocityPos = in->offset;
    in->offset += noteOnEvents;
    jint unknownControllerPos = in->offset;
    in->offset += unknownControllerEvents;
    jint offVelocityPos = in->offset;
    in->offset += noteOffEvents;
    jint modulationWheelLsbPos = in->offset;
    in->offset += modulationWheelLsbEvents;
    jint channelVolumeLsbPos = in->offset;
    in->offset += channelVolumeLsbEvents;
    jint panLsbPos = in->offset;
    in->offset += panLsbEvents;
    jint bankSelectPos = in->offset;
    in->offset += bankSelectEvents;
    jint pitchWheelLsbPos = in->offset;
    in->offset += pitchWheelEvents;
    jint nonRegisteredMsbPos = in->offset;
    in->offset += nonRegisteredMsbEvents;
    jint nonRegisteredLsbPos = in->offset;
    in->offset += nonRegisteredLsbEvents;
    jint registeredMsbPos = in->offset;
    in->offset += registeredMsbEvents;
    jint registeredLsbPos = in->offset;
    in->offset += registeredLsbEvents;
    jint tempoPos = in->offset;
    in->offset += tempoChanges * 3;
    this->midiBytes = jvm::JArray<jbyte>(midiLen);
    jvm::Ref<Buffer> out = jvm::jnew<Buffer>(this->midiBytes);
    out->p4(1297377380);
    out->p4(6);
    out->p2(tracks > 1 ? 1 : 0);
    out->p2(tracks);
    out->p2(division);
    in->offset = deltaTimePos;
    jint channel = 0;
    jint keyDelta = 0;
    jint onVelocityDelta = 0;
    jint offVelocityDelta = 0;
    jint pitchWheelDelta = 0;
    jint channelPressureDelta = 0;
    jint keyPressureDelta = 0;
    jvm::JArray<jint> values = jvm::JArray<jint>(128);
    controller = 0;
    for (jint t = 0; t < tracks; t++) {
        {
            out->p4(1297379947);
            out->offset += 4;
            jint trackStart = out->offset;
            jint statusType = -1;
            while (true) {
                while (true) {
                    jint deltaTime = in->gVarInt();
                    out->pVarInt(deltaTime);
                    jint eventByte = in->data[i++] & 0xFF;
                    jboolean statusChanged = eventByte != statusType;
                    statusType = eventByte & 0xF;
                    if (eventByte == 7) {
                        if (statusChanged) {
                            out->p1(255);
                        }
                        out->p1(47);
                        out->p1(0);
                        out->psize4(out->offset - trackStart);
                        goto track_continue1;
                    }
                    if (eventByte == 23) {
                        if (statusChanged) {
                            out->p1(255);
                        }
                        out->p1(81);
                        out->p1(3);
                        out->p1((jint)in->data[tempoPos++]);
                        out->p1((jint)in->data[tempoPos++]);
                        out->p1((jint)in->data[tempoPos++]);
                    } else {
                        channel ^= eventByte >> 4;
                        if (statusType == 0) {
                            if (statusChanged) {
                                out->p1(channel + 144);
                            }
                            keyDelta += in->data[keyPos++];
                            onVelocityDelta += in->data[onVelocityPos++];
                            out->p1(keyDelta & 0x7F);
                            out->p1(onVelocityDelta & 0x7F);
                        } else if (statusType == 1) {
                            if (statusChanged) {
                                out->p1(channel + 128);
                            }
                            keyDelta += in->data[keyPos++];
                            offVelocityDelta += in->data[offVelocityPos++];
                            out->p1(keyDelta & 0x7F);
                            out->p1(offVelocityDelta & 0x7F);
                        } else if (statusType == 2) {
                            if (statusChanged) {
                                out->p1(channel + 176);
                            }
                            controller = (controller + in->data[statusAndChannel++]) & 0x7F;
                            out->p1(controller);
                            jbyte valueDelta = 0;
                            if ((controller == 0) || (controller == 32)) {
                                valueDelta = in->data[bankSelectPos++];
                            } else if (controller == 1) {
                                valueDelta = in->data[modulationWheelMsbPos++];
                            } else if (controller == 33) {
                                valueDelta = in->data[modulationWheelLsbPos++];
                            } else if (controller == 7) {
                                valueDelta = in->data[channelVolumeMsbPos++];
                            } else if (controller == 39) {
                                valueDelta = in->data[channelVolumeLsbPos++];
                            } else if (controller == 10) {
                                valueDelta = in->data[panMsbPos++];
                            } else if (controller == 42) {
                                valueDelta = in->data[panLsbPos++];
                            } else if (controller == 99) {
                                valueDelta = in->data[nonRegisteredMsbPos++];
                            } else if (controller == 98) {
                                valueDelta = in->data[nonRegisteredLsbPos++];
                            } else if (controller == 101) {
                                valueDelta = in->data[registeredMsbPos++];
                            } else if (controller == 100) {
                                valueDelta = in->data[registeredLsbPos++];
                            } else if ((controller == 64) || (controller == 65) || (controller == 120) || (controller == 121) || (controller == 123)) {
                                valueDelta = in->data[otherKnownControllerPos++];
                            } else {
                                valueDelta = in->data[unknownControllerPos++];
                            }
                            jint controllerValue = valueDelta + values[controller];
                            values[controller] = controllerValue;
                            out->p1(controllerValue & 0x7F);
                        } else if (statusType == 3) {
                            if (statusChanged) {
                                out->p1(channel + 224);
                            }
                            pitchWheelDelta += in->data[pitchWheelLsbPos++];
                            pitchWheelDelta += in->data[pitchWheelMsbPos++] << 7;
                            out->p1(pitchWheelDelta & 0x7F);
                            out->p1((pitchWheelDelta >> 7) & 0x7F);
                        } else if (statusType == 4) {
                            if (statusChanged) {
                                out->p1(channel + 208);
                            }
                            channelPressureDelta += in->data[channelPressurePos++];
                            out->p1(channelPressureDelta & 0x7F);
                        } else if (statusType == 5) {
                            if (statusChanged) {
                                out->p1(channel + 160);
                            }
                            keyDelta += in->data[keyPos++];
                            keyPressureDelta += in->data[keyPressurePos++];
                            out->p1(keyDelta & 0x7F);
                            out->p1(keyPressureDelta & 0x7F);
                        } else if (statusType == 6) {
                            if (statusChanged) {
                                out->p1(channel + 192);
                            }
                            out->p1((jint)in->data[bankSelectPos++]);
                        } else {
                            throw jvm::RuntimeException();
                        }
                    }
                }
            }
        }
        track_continue1:;
    }
}

Song::~Song() {
}

// client!rf.a (Lclient!ve;II)Lclient!rf;
jvm::Ref<Song> Song::create(jvm::Ref<Js5> archive, jint group, jint file) {
    jvm::JArray<jbyte> bytes = archive->fetchFile(group, file);
    return bytes == nullptr ? jvm::Ref<Song>() : jvm::jnew<Song>(jvm::jnew<Buffer>(bytes));
}

// client!rf.a ()V
void Song::releasePrograms() {
    this->programs = nullptr;
}

// client!rf.b ()V
void Song::createPrograms() {
    if (this->programs != nullptr) {
        return;
    }
    this->programs = jvm::jnew<HashTable>(16);
    jvm::JArray<jint> banks = jvm::JArray<jint>(16);
    jvm::JArray<jint> programs = jvm::JArray<jint>(16);
    banks[9] = programs[9] = 128;
    jvm::Ref<MidiDecoder> song = jvm::jnew<MidiDecoder>(this->midiBytes);
    jint trackCount = song->getTrackCount();
    jint track = 0;
    for (track = 0; track < trackCount; track++) {
        song->loadTrackPosition(track);
        song->addDeltaTime(track);
        song->saveTrackPosition(track);
    }
    do {
        {
            while (true) {
                track = song->getNextTrack();
                jint time_ = song->times[track];
                while (song->times[track] == time_) {
                    song->loadTrackPosition(track);
                    jint event = song->getNextEvent(track);
                    if (event == 1) {
                        song->loadEndOfTrackPosition();
                        song->saveTrackPosition(track);
                        goto nextTrack_continue1;
                    }
                    jint eventType = event & 0xF0;
                    jint controller = 0;
                    jint data1 = 0;
                    jint data2 = 0;
                    if (eventType == 176) {
                        controller = event & 0xF;
                        data1 = (event >> 8) & 0x7F;
                        data2 = (event >> 16) & 0x7F;
                        if (data1 == 0) {
                            banks[controller] = (banks[controller] & -2080769) + (data2 << 14);
                        }
                        if (data1 == 32) {
                            banks[controller] = (banks[controller] & -16257) + (data2 << 7);
                        }
                    }
                    if (eventType == 192) {
                        controller = event & 0xF;
                        data1 = (event >> 8) & 0x7F;
                        programs[controller] = banks[controller] + data1;
                    }
                    if (eventType == 144) {
                        controller = event & 0xF;
                        data1 = (event >> 8) & 0x7F;
                        data2 = (event >> 16) & 0x7F;
                        if (data2 > 0) {
                            jint program = programs[controller];
                            jvm::Ref<ByteArrayNode> node = jvm::jcast<ByteArrayNode>(this->programs->get((jlong)program));
                            if (node == nullptr) {
                                node = jvm::jnew<ByteArrayNode>(jvm::JArray<jbyte>(128));
                                this->programs->put(node, (jlong)program);
                            }
                            node->value[data1] = (jbyte)1;
                        }
                    }
                    song->addDeltaTime(track);
                    song->saveTrackPosition(track);
                }
            }
        }
        nextTrack_continue1:;
    } while (!song->hasNextTrack());
}


} // namespace rt4
