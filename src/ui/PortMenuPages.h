#ifndef RT4_PORTMENUPAGES_H
#define RT4_PORTMENUPAGES_H

#include <memory>
#include <functional>
#include <string>
#include <vector>

namespace rt4 {

class Client;

// What is on each page of the port's menu, and what its rows do
class PortMenuPages {
    Client& client_;

public:
    explicit PortMenuPages(Client& client);
    ~PortMenuPages();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only PortMenuPages.cpp knows

    enum Page { SETTINGS, DISPLAY, GRAPHICS, SCENE, DISPLAY_MODE, WINDOW_SIZE, SERVERS, EDIT_SERVER, GAMEPAD, BUTTONS, PAGES };

    // What can be typed in
    struct Field {
        std::string text;
        size_t most;                  // letters
        std::function<bool(char)> takes;
    };

    struct Row {
        std::string label, value, hint;
        bool isUsable = true;
        bool isOfMode = true;             // or it is for the other kind of graphics, or a window: a console leaves it out
        std::function<void(int)> change;  // to the next or previous (-1) value, with left and right
        std::function<void()> follow;     // to the page it leads to, with right
        std::function<void()> choose;     // with enter; without this that changes it or follows it
        Field* field = nullptr;

        Row(const std::string& label, const std::string& value, const std::string& hint) : label(label), value(value), hint(hint) {}
    };

    struct Size { int width, height; };

    Page page = SETTINGS;
    int row = 0;  // the picked one

    std::string title();
    std::vector<Row> rows();
    void open(Page page);
    void back();  // to the page that led here, or closes the menu

    bool isFullScreen();
    Size windowSize();
};

} // namespace rt4

#endif
