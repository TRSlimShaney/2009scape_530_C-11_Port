#ifndef RT4_MATERIALS_H
#define RT4_MATERIALS_H

#include <vector>

namespace rt4 {

// What a surface is of, besides its texture: shiny, water, lava... They set up OpenGL's texture units
// and programs, one at a time, for what is drawn next.
class Materials {
public:
    // As the texture's data has it
    enum Type { NONE, SPECULAR, LIQUID, UNDERWATER, WATER, WATERFALL, UNLIT };
    // What of the texture's own a material takes over
    enum Replaced { TEXTURE = 1, COLORS = 2, ALPHA = 4, MATRIX = 8 };

    static void prepareNoise();  // slow the first time; load does it too
    static void load();          // for a new OpenGL context
    static void unload();

    static void set(Type type, int argument);  // the argument's meaning depends on the type
    static void clear() { set(NONE, 0); }
    static int replaced();

    // While the bottom of the water is drawn everything is UNDERWATER; its argument is the height of the
    // surface, or -1.
    static void beginBottom();
    static void endBottom();
    static void disableDepthCoordinates();  // which beginBottom turns on: the vertices' depths
    static int depthTextureUnit();
    static void darkenSurface();  // draws the water's surface in the color of deep water

    static void setCamera(double pitch, double yaw, double x, double y, double height);
    static void setWaterColor(int rgb);
    static void setWaterDepth(int depth);  // at which nothing can be seen any more
    static void getWaterFogColor(float rgba[4]);
};

} // namespace rt4

#endif
