#ifndef RT4_MUSICPLAYER_H
#define RT4_MUSICPLAYER_H

namespace rt4 {

class Client;

// The music of the place where the player is, and jingles in between.
class MusicPlayer {
    Client& client_;


public:
    explicit MusicPlayer(Client& client) : client_(client) {}

    int groupId = -1;    // of the song that the place has; -1: none
    int titleSong = 0;  // of the title screen

    void playSong(int songId);
    void playJingle(int jingleId);
    void setVolume(int volume);  // 0 to 255, by the player

    void update();  // every cycle
};

} // namespace rt4

#endif
