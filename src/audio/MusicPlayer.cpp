#include "audio/MusicPlayer.h"

#include "audio/MidiPlayer.h"
#include "client/Archives.h"
#include "config/Preferences.h"
#include "net/ClientProt.h"
#include "core/Packet.h"
#include "net/Protocol.h"

namespace rt4 {

int MusicPlayer::groupId = -1;
int MusicPlayer::titleSong;

void MusicPlayer::playSong(int songId) {
    if (!MidiPlayer::jingle) {
        if (songId == -1) MidiPlayer::stop();
        else if ((groupId != songId || !MidiPlayer::isPlaying()) && Preferences::musicVolume != 0) MidiPlayer::fadeTo(Archives::all[Archives::MUSIC], songId, Preferences::musicVolume);
    }
    groupId = songId;
}

void MusicPlayer::playJingle(int jingleId) {
    if (Preferences::musicVolume == 0 || jingleId == -1) return;
    MidiPlayer::cutTo(Archives::all[Archives::JINGLES], jingleId, Preferences::musicVolume);
    MidiPlayer::jingle = true;
}

void MusicPlayer::setVolume(int volume) {
    if (Preferences::musicVolume == 0 && groupId != -1) {
        MidiPlayer::cutTo(Archives::all[Archives::MUSIC], groupId, volume);
        MidiPlayer::jingle = false;
    } else if (volume == 0) {
        MidiPlayer::stop();
        MidiPlayer::jingle = false;
    } else {
        MidiPlayer::setVolume(volume);
    }
    Preferences::musicVolume = volume;
}

void MusicPlayer::update() {
    if (MidiPlayer::isPlaying()) return;
    const bool wantsMusic = Preferences::musicVolume != 0 && groupId != -1;
    if (MidiPlayer::jingle) {
        if (wantsMusic) MidiPlayer::cutTo(Archives::all[Archives::MUSIC], groupId, Preferences::musicVolume);
        MidiPlayer::jingle = false;
    } else if (wantsMusic) {
        // The server chooses the next song.
        Protocol::outboundBuffer->p1isaac(ClientProt::SOUND_SONGEND);
        Protocol::outboundBuffer->p4(groupId);
        groupId = -1;
    }
}

} // namespace rt4
