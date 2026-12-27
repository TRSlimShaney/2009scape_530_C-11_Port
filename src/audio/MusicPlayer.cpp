#include "audio/MusicPlayer.h"

#include "client/Client.h"
#include "audio/MidiPlayer.h"
#include "client/Archives.h"
#include "config/Preferences.h"
#include "net/ClientProt.h"
#include "core/Packet.h"
#include "net/Protocol.h"

namespace rt4 {


void MusicPlayer::playSong(int songId) {
    if (!theClient().midiPlayer.jingle) {
        if (songId == -1) theClient().midiPlayer.stop();
        else if ((groupId != songId || !theClient().midiPlayer.isPlaying()) && theClient().preferences.musicVolume != 0) theClient().midiPlayer.fadeTo(theClient().archives.all[Archives::MUSIC], songId, theClient().preferences.musicVolume);
    }
    groupId = songId;
}

void MusicPlayer::playJingle(int jingleId) {
    if (theClient().preferences.musicVolume == 0 || jingleId == -1) return;
    theClient().midiPlayer.cutTo(theClient().archives.all[Archives::JINGLES], jingleId, theClient().preferences.musicVolume);
    theClient().midiPlayer.jingle = true;
}

void MusicPlayer::setVolume(int volume) {
    if (theClient().preferences.musicVolume == 0 && groupId != -1) {
        theClient().midiPlayer.cutTo(theClient().archives.all[Archives::MUSIC], groupId, volume);
        theClient().midiPlayer.jingle = false;
    } else if (volume == 0) {
        theClient().midiPlayer.stop();
        theClient().midiPlayer.jingle = false;
    } else {
        theClient().midiPlayer.setVolume(volume);
    }
    theClient().preferences.musicVolume = volume;
}

void MusicPlayer::update() {
    if (theClient().midiPlayer.isPlaying()) return;
    const bool wantsMusic = theClient().preferences.musicVolume != 0 && groupId != -1;
    if (theClient().midiPlayer.jingle) {
        if (wantsMusic) theClient().midiPlayer.cutTo(theClient().archives.all[Archives::MUSIC], groupId, theClient().preferences.musicVolume);
        theClient().midiPlayer.jingle = false;
    } else if (wantsMusic) {
        // The server chooses the next song.
        theClient().protocol.outboundBuffer.p1isaac(ClientProt::SOUND_SONGEND);
        theClient().protocol.outboundBuffer.p4(groupId);
        groupId = -1;
    }
}

} // namespace rt4
