#ifndef RT4_CORE_ERRORS_H
#define RT4_CORE_ERRORS_H

#include <exception>
#include <string>

namespace rt4 {

// What the game throws. Running out of memory is a std::bad_alloc, which isn't one of these.
class Error : public std::exception {
public:
    Error() : Error("Error", "") {}
    explicit Error(const std::string& message) : Error("Error", message) {}
    const char* what() const noexcept override { return text_.c_str(); }  // the kind and the message
    const std::string& message() const { return message_; }

protected:
    Error(const char* kind, const std::string& message);

private:
    std::string message_, text_;
};

#define RT4_ERROR(Name, Base)                                            \
    class Name : public Base {                                           \
    public:                                                              \
        Name() : Base(#Name, "") {}                                      \
        explicit Name(const std::string& message) : Base(#Name, message) {} \
                                                                         \
    protected:                                                           \
        Name(const char* kind, const std::string& message) : Base(kind, message) {} \
    };

RT4_ERROR(NullError, Error)           // a null Ref or Array was used
RT4_ERROR(BoundsError, Error)         // an index outside what it is for
RT4_ERROR(SizeError, Error)           // a negative length
RT4_ERROR(DivisionError, Error)       // by zero
RT4_ERROR(CastError, Error)           // an object of another class
RT4_ERROR(StateError, Error)          // not now
RT4_ERROR(ArgumentError, Error)       // not with that
RT4_ERROR(NumberError, ArgumentError)  // a text that isn't one
RT4_ERROR(IoError, Error)             // files and connections
RT4_ERROR(EndOfFile, IoError)

#undef RT4_ERROR

// What only a build with RT4_CHECKED notices: an index or a null that the code before it should have turned
// down. How often that happened; damaged files and packets must never get this far (tests/unit/test_damage.cpp, and test_scene --damage).
int missedChecks();
void noteMissedCheck();

// With RT4_TRACE=<text> in the environment, prints the stack for whatever has the text in it, or for all of
// it with RT4_TRACE=*. Every Error calls it, and main for std::terminate and crashes.
void traceError(const std::string& what);

} // namespace rt4

#endif
