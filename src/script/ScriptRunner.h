#ifndef RT4_SCRIPTRUNNER_H
#define RT4_SCRIPTRUNNER_H


namespace rt4 {

class Client;
struct HookRequest;

class ScriptRunner {
public:
    // Runs a script. What goes wrong is reported, and ends it.
    static void run(Client& client, const HookRequest& request, int mostInstructions = 200000);
};

} // namespace rt4

#endif
