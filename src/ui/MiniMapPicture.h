#ifndef RT4_MINIMAPPICTURE_H
#define RT4_MINIMAPPICTURE_H

#include <vector>

#include "core/Object.h"
#include "graphics/Sprite.h"

namespace rt4 {

class Client;
class LocType;
class SmallPicture;
class SoftwareSprite;

// The ground, walls and scenery of the minimap, that are drawn once for each level of the loaded map
class MiniMapPicture {
    Client& client_;


public:
    explicit MiniMapPicture(Client& client);
    ~MiniMapPicture();

    static const int SIZE = 512, BORDER = 48;  // of pixels. A tile has 4 by 4 of them.

    struct Icon { int loc, x, y; };  // and its tile

    Ref<Sprite> sprite;       // null until it has been drawn
    Ref<SmallPicture> small;  // instead of it in the console profile of SD
    bool isThere() const { return sprite != nullptr || small != nullptr; }
    std::vector<Icon> icons;

    // On a console where the map is only there while a button is held, nothing is drawn before that, once for each map.
    bool update(int level);  // draws it if it is of another level. False if it wasn't, or if something for it is not there yet.
    void forget();           // the map is another one: update will draw it again
    void clear();            // and there is none until then
    int timesDrawn() const { return timesDrawn_; }  // changes whenever the picture may have

private:
    Ref<SoftwareSprite> s_unfinished;
    Ref<SmallPicture> spare_;  // the last one, for the next: a third of a megabyte seldom finds a place again
    int s_level = -1;  // or -1
    int waitingLevel_ = -1;  // that isn't drawn as long as the map isn't shown, or -1
    int timesDrawn_ = 0;

    void drawGround(int level);
    void findIcons(int level);
    bool drawLocs(int level);
};

} // namespace rt4

#endif
