#include "net/ReflectionCheck.h"

#include <algorithm>

#include "core/Errors.h"
#include "core/Packet.h"
#include "core/Text.h"

namespace rt4 {

std::vector<ReflectionCheck::Check> ReflectionCheck::all;

namespace {

enum Type { GET_FIELD, SET_FIELD, FIELD_MODIFIERS, CALL_METHOD, METHOD_MODIFIERS };

std::string readName(Packet& in) { return in.gjstr().toUtf8(); }

bool isClassOfJava(const std::string& name) {
    static const char* const STARTS[] = {"java.", "javax.", "sun.", "jdk.", "com.sun."};
    if (name.size() == 1) return std::string("BISJZFDC").find(name) != std::string::npos;  // byte, int...
    return std::any_of(std::begin(STARTS), std::end(STARTS), [&](const std::string& start) { return name.compare(0, start.size(), start) == 0; });
}

ReflectionCheck::Question readQuestion(Packet& in) {
    const int type = in.g1();
    if (type > METHOD_MODIFIERS) return {ReflectionCheck::NOT_ASKED, ""};
    const bool isMethod = type >= CALL_METHOD;
    std::vector<std::string> classes(1, readName(in));
    const std::string member = readName(in);
    if (type == SET_FIELD) in.g4();
    if (isMethod) {
        const int arguments = in.g1();
        for (int i = 0; i < arguments; i++) classes.push_back(readName(in));
        for (int i = 0; i < arguments && type == CALL_METHOD; i++) {
            const int length = in.g4();
            if (length < 0 || length > in.data.length() - in.offset) return {ReflectionCheck::UNREADABLE, ""};
            in.offset += length;
        }
    }
    if (!std::all_of(classes.begin(), classes.end(), isClassOfJava)) return {ReflectionCheck::UNKNOWN_CLASS, ""};
    return {isMethod ? ReflectionCheck::NO_METHOD : ReflectionCheck::NO_FIELD, member};
}

} // namespace

void ReflectionCheck::read(Packet& in) {
    Check check;
    check.questions.resize(in.g1());
    check.id = in.g4();
    for (Question& question : check.questions) {
        try {
            question = readQuestion(in);
        } catch (const Error&) {
            question = {UNREADABLE, ""};
        }
    }
    all.push_back(check);
}

void ReflectionCheck::answerAll(Packet& out) {
    for (const Check& check : all) {
        out.p1isaac(163);
        out.p1(0);
        const int start = out.offset;
        out.p4(check.id);
        for (const Question& question : check.questions) out.p1(question.answer);
        out.addcrc(start);
        out.psize1(out.offset - start);
    }
    all.clear();
}

} // namespace rt4
