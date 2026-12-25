#ifndef RT4_MUSICPLAYER_H
#define RT4_MUSICPLAYER_H

namespace rt4 {

// The music of the place where the player is, and jingles in between.
class MusicPlayer {
public:
    static int groupId;    // of the song that the place has; -1: none
    static int titleSong;  // of the title screen

    static void playSong(int songId);
    static void playJingle(int jingleId);
    static void setVolume(int volume);  // 0 to 255, by the player

    static void update();  // every cycle
};

} // namespace rt4

#endif
