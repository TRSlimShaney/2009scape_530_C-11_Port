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

int MusicPlayer::groupId = -1;
int MusicPlayer::titleSong;

MusicPlayer::MusicPlayer() {
}

MusicPlayer::~MusicPlayer() {
}

void MusicPlayer::playSong(int songId) {
    if (songId == -1 && !MidiPlayer::jingle) {
        MidiPlayer::stop();
    } else if (songId != -1 && ((groupId != songId) || !MidiPlayer::isPlaying()) && Preferences::musicVolume != 0 && !MidiPlayer::jingle) {
        MidiPlayer::playFadeOut(songId, client::js5Archive6, Preferences::musicVolume);
    }
    groupId = songId;
}

void MusicPlayer::playJingle(int length, int jingleGroupId) {
    if (Preferences::musicVolume != 0 && jingleGroupId != -1) {
        MidiPlayer::playImmediate(client::js5Archive11, jingleGroupId, Preferences::musicVolume);
        MidiPlayer::jingle = true;
    }
}

} // namespace rt4
