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
    if (!client_.midiPlayer.jingle) {
        if (songId == -1) client_.midiPlayer.stop();
        else if ((groupId != songId || !client_.midiPlayer.isPlaying()) && client_.preferences.musicVolume != 0) client_.midiPlayer.fadeTo(client_.archives.all[Archives::MUSIC], songId, client_.preferences.musicVolume);
    }
    groupId = songId;
}

void MusicPlayer::playJingle(int jingleId) {
    if (client_.preferences.musicVolume == 0 || jingleId == -1) return;
    client_.midiPlayer.cutTo(client_.archives.all[Archives::JINGLES], jingleId, client_.preferences.musicVolume);
    client_.midiPlayer.jingle = true;
}

void MusicPlayer::setVolume(int volume) {
    if (client_.preferences.musicVolume == 0 && groupId != -1) {
        client_.midiPlayer.cutTo(client_.archives.all[Archives::MUSIC], groupId, volume);
        client_.midiPlayer.jingle = false;
    } else if (volume == 0) {
        client_.midiPlayer.stop();
        client_.midiPlayer.jingle = false;
    } else {
        client_.midiPlayer.setVolume(volume);
    }
    client_.preferences.musicVolume = volume;
}

void MusicPlayer::update() {
    if (client_.midiPlayer.isPlaying()) return;
    const bool wantsMusic = client_.preferences.musicVolume != 0 && groupId != -1;
    if (client_.midiPlayer.jingle) {
        if (wantsMusic) client_.midiPlayer.cutTo(client_.archives.all[Archives::MUSIC], groupId, client_.preferences.musicVolume);
        client_.midiPlayer.jingle = false;
    } else if (wantsMusic) {
        // The server chooses the next song.
        client_.protocol.outboundBuffer.p1isaac(ClientProt::SOUND_SONGEND);
        client_.protocol.outboundBuffer.p4(groupId);
        groupId = -1;
    }
}

} // namespace rt4
