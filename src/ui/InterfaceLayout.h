// Gives the components of the interfaces their places and sizes, which may depend on what they are in.
#ifndef RT4_UI_INTERFACELAYOUT_H
#define RT4_UI_INTERFACELAYOUT_H

namespace rt4 {

class Client;
class Component;

class InterfaceLayout {
public:
    // runsScripts: those of the components for when their size changes
    static void fitAll(Client& client, bool runsScripts);
    static void fitContents(Client& client, const Component& layer, bool runsScripts);
    static void fit(Client& client, Component& component);
};

} // namespace rt4

#endif
