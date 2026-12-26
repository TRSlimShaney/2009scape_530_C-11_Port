// SMAA 1x (Jimenez et al., third_party/smaa) over a rectangle of the frame being drawn. An addition
// of this port: the original client only has multisampling. Off unless configured, so the HD renderer
// draws what the original's does.
//
// The passes follow slim_platform's gl_sdl.c (MIT). They run in GLSL 3.30, which
// needs OpenGL 3.3 from the compatibility context; without it apply() says so once and does nothing.
#ifndef RT4_PLATFORM_SMAA_H
#define RT4_PLATFORM_SMAA_H

#include <string>

namespace platform {

class Smaa {
public:
    enum Preset { OFF, LOW, MEDIUM, HIGH, ULTRA };

    // "off", "low", "medium", "high", "ultra" or "on" (high). False, changing nothing, for another.
    static bool parse(const std::string& name, Preset& preset);
    static const char* name(Preset preset);

    static void setPreset(Preset preset) { preset_ = preset; }
    static Preset preset() { return preset_; }
    // Whether the current context can do it.
    static bool supported();

    // Anti-aliases a rectangle of the bound framebuffer, in the window's coordinates as
    // glViewport takes them (y up). The GL state is left as it was.
    static void apply(int x, int y, int width, int height);

private:
    static Preset preset_;
};

} // namespace platform

#endif
