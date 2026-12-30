// The settings of the game's Graphics Options: what each change needs beside its new value. For the game's own
// screen (SettingInstructions.cpp) and the port's menu (PortMenuPages.cpp).
#ifndef RT4_GRAPHICSSETTINGS_H
#define RT4_GRAPHICSSETTINGS_H

namespace rt4 {

class Client;

class GraphicsSettings {
public:
    static void setBrightness(Client& client, int brightness);  // 1 to 4
    static void setAllLevelsVisible(Client& client, bool visible);
    static void setRemoveRoofsSelectively(Client& client, bool selectively);
    static void setGroundDecorations(Client& client, bool shown);
    static void setHighDetailTextures(Client& client, bool high);
    static void setSceneryShadows(Client& client, int type);  // 0 to 2
    static void setHighDetailLighting(Client& client, bool high);
    static void setHighWaterDetail(Client& client, bool high);
    static void setFog(Client& client, bool on);
    static void save(Client& client);  // for those that need nothing else; the server is told, too
};

} // namespace rt4

#endif
