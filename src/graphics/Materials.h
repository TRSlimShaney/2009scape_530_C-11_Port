#ifndef RT4_MATERIALS_H
#define RT4_MATERIALS_H

#include <memory>
#include <vector>

namespace rt4 {

class Client;

// What a surface is of, besides its texture: shiny, water, lava... They set up OpenGL's texture units
// and programs, one at a time, for what is drawn next.
class Materials {
    Client& client_;

public:
    explicit Materials(Client& client);
    ~Materials();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only Materials.cpp knows

    // As the texture's data has it
    enum Type { NONE, SPECULAR, LIQUID, UNDERWATER, WATER, WATERFALL, UNLIT };
    // What of the texture's own a material takes over
    enum Replaced { TEXTURE = 1, COLORS = 2, ALPHA = 4, MATRIX = 8 };

    void prepareNoise();  // slow the first time; load does it too
    void load();          // for a new OpenGL context
    void unload();

    void set(Type type, int argument);  // the argument's meaning depends on the type
    void clear() { set(NONE, 0); }
    int replaced();

    // While the bottom of the water is drawn everything is UNDERWATER; its argument is the height of the
    // surface, or -1.
    void beginBottom();
    void endBottom();
    void disableDepthCoordinates();  // which beginBottom turns on: the vertices' depths
    int depthTextureUnit();
    void darkenSurface();  // draws the water's surface in the color of deep water

    void setCamera(double pitch, double yaw, double x, double y, double height);
    void setWaterColor(int rgb);
    void setWaterDepth(int depth);  // at which nothing can be seen any more
    void getWaterFogColor(float rgba[4]);
};

} // namespace rt4

#endif
