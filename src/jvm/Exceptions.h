// The Java exception types that the game code throws or catches.
// See PORTING_PLAN.md section 4.5 for how the 164 catch sites are triaged.
#ifndef RT4_JVM_EXCEPTIONS_H
#define RT4_JVM_EXCEPTIONS_H

#include <exception>
#include <string>

namespace jvm {

class Throwable : public std::exception {
public:
    Throwable() {}
    explicit Throwable(const std::string& message) : message_(message) {}
    virtual ~Throwable() throw() {}
    virtual const char* what() const throw() { return message_.c_str(); }
    const std::string& getMessage() const { return message_; }
private:
    std::string message_;
};

#define RT4_DECLARE_EXCEPTION(Name, Base)                                   \
    class Name : public Base {                                              \
    public:                                                                 \
        Name() : Base(#Name) {}                                             \
        explicit Name(const std::string& m) : Base(std::string(#Name ": ") + m) {} \
    };

RT4_DECLARE_EXCEPTION(Exception, Throwable)
RT4_DECLARE_EXCEPTION(Error, Throwable)
RT4_DECLARE_EXCEPTION(OutOfMemoryError, Error)
RT4_DECLARE_EXCEPTION(RuntimeException, Exception)
RT4_DECLARE_EXCEPTION(NullPointerException, RuntimeException)
RT4_DECLARE_EXCEPTION(ArrayIndexOutOfBoundsException, RuntimeException)
RT4_DECLARE_EXCEPTION(NegativeArraySizeException, RuntimeException)
RT4_DECLARE_EXCEPTION(ArithmeticException, RuntimeException)
RT4_DECLARE_EXCEPTION(IllegalArgumentException, RuntimeException)
RT4_DECLARE_EXCEPTION(IllegalStateException, RuntimeException)
RT4_DECLARE_EXCEPTION(IllegalMonitorStateException, RuntimeException)
RT4_DECLARE_EXCEPTION(ClassCastException, RuntimeException)
RT4_DECLARE_EXCEPTION(IOException, Exception)
RT4_DECLARE_EXCEPTION(EOFException, IOException)
RT4_DECLARE_EXCEPTION(InterruptedException, Exception)

// Thrown by every generated stub that has not been hand-ported yet.
RT4_DECLARE_EXCEPTION(NotPorted, Error)

#undef RT4_DECLARE_EXCEPTION

} // namespace jvm

#define RT4_NOT_PORTED(where) throw ::jvm::NotPorted(where)

#endif
