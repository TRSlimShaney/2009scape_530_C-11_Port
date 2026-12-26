#ifndef RT4_REFLECTIONCHECK_H
#define RT4_REFLECTIONCHECK_H

#include <cstdint>
#include <string>
#include <vector>

namespace rt4 {

class Packet;

// To find changed clients, the server can ask about fields and methods of the original's Java classes.
// This client has none, and says for each why it can't tell, with the numbers of the original.
class ReflectionCheck {
public:
    enum Answer { UNKNOWN_CLASS = -1, UNREADABLE = -4, NO_FIELD = -5, NO_METHOD = -6, NOT_ASKED = -19 };
    struct Question {
        Answer answer;
        std::string member;  // of a class of Java itself; those are known
    };
    struct Check {
        int id;
        std::vector<Question> questions;
    };
    static std::vector<Check> all;  // that came in the last cycle

    static void read(Packet& in);
    static void answerAll(Packet& out);
};

} // namespace rt4

#endif
