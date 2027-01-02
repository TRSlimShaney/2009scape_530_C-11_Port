#ifndef RT4_WORLDMAPDRAWING_H
#define RT4_WORLDMAPDRAWING_H

#include <vector>

#include "config/MapLabel.h"
#include "ui/WorldMapFont.h"
#include "ui/WorldMapTiles.h"

namespace rt4 {

class Client;

// Draws tiles of the world map in an area of the software renderer's picture.
class WorldMapDrawing {
    Client& client_;

public:
    struct Area { int left, top, right, bottom; };

    // tiles: those to show, also ones outside of the map
    WorldMapDrawing(Client& client, const WorldMapTiles& map, const Area& tiles, const Area& screen, bool isCutLeft = false, bool isCutAbove = false);  // cut: so there is room for one more tile

    void drawTiles() const;
    // Those of the icon highlighted get a light that strong behind them (0 to 50); -1 if none
    void drawIcons(int highlighted, int strength) const;
    void drawLabels(const std::vector<MapLabel>& labels, const WorldMapFonts& fonts, float zoom) const;

private:
    struct Span { int start, size; };
    struct Box { int x, y, width, height; };

    const WorldMapTiles& map_;
    const Area tiles_, screen_;
    int scaleX_, scaleY_;  // pixels in a tile, * 65536
    const bool isCutLeft_, isCutAbove_;

    Span column(int x) const;
    Span row(int y) const;
    template <typename Draw> void forTiles(const Area& tiles, const Draw& draw) const;

    void drawTile(const WorldMapTiles::Chunk* chunk, int x, int y, const Box& box) const;
    static void drawShape(Client& client, const Box& box, int shape, int turns, int color, bool fillsRest, int rest);
    static void drawWall(Client& client, const Box& box, int wall);
    static void drawScenery(Client& client, const Box& box, int scenery);
};

} // namespace rt4

#endif
