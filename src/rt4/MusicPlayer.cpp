// rt4/MusicPlayer.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/MusicPlayer.h"

#include "rt4/Js5.h"
#include "rt4/MidiPlayer.h"
#include "rt4/Preferences.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- MusicPlayer -----------------------------------------------------------

jint MusicPlayer::groupId = -1;
jint MusicPlayer::titleSong;

MusicPlayer::MusicPlayer() {
}

MusicPlayer::~MusicPlayer() {
}

// client!li.a (ZI)V
void MusicPlayer::playSong(jint songId) {
    if (songId == -1 && !MidiPlayer::jingle) {
        MidiPlayer::stop();
    } else if (songId != -1 && ((MusicPlayer::groupId != songId) || !MidiPlayer::isPlaying()) && Preferences::musicVolume != 0 && !MidiPlayer::jingle) {
        MidiPlayer::playFadeOut(songId, client::js5Archive6, Preferences::musicVolume);
    }
    MusicPlayer::groupId = songId;
}

// client!wj.a (IIB)V
void MusicPlayer::playJingle(jint length, jint jingleGroupId) {
    if (Preferences::musicVolume != 0 && jingleGroupId != -1) {
        MidiPlayer::playImmediate(client::js5Archive11, jingleGroupId, Preferences::musicVolume);
        MidiPlayer::jingle = true;
    }
}


} // namespace rt4
