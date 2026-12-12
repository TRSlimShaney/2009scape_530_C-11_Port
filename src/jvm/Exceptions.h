// The Java exception types that the game code throws or catches.
// See PORTING_PLAN.md section 4.5 for how the 164 catch sites are triaged.
#ifndef RT4_JVM_EXCEPTIONS_H
#define RT4_JVM_EXCEPTIONS_H

#include <exception>
#include <string>

namespace jvm {

class Throwable : public std::exception {
public:
    Throwable() : name_("Throwable"), hasMessage_(false) { build(); }
    explicit Throwable(const std::string& message) : name_("Throwable"), message_(message), hasMessage_(true) { build(); }
    virtual ~Throwable() throw() {}

    // "Name: message", or "Name" when there is no message (like Throwable.toString()).
    virtual const char* what() const throw() { return what_.c_str(); }
    // Java's getMessage(); hasMessage() is false where Java would return null.
    const std::string& getMessage() const { return message_; }
    bool hasMessage() const { return hasMessage_; }
    // getClass().getSimpleName()
    const char* getClassName() const { return name_; }

protected:
    Throwable(const char* name, const std::string* message)
        : name_(name), message_(message ? *message : std::string()), hasMessage_(message != 0) { build(); }

public:
    // Debugging: with RT4_TRACE=<text> in the environment, prints a native stack trace for every
    // Throwable whose toString() contains <text> (RT4_TRACE=* for all). main() also uses it for
    // std::terminate and crashes.
    static void traceThrowable(const std::string& what);

private:
    void build() {
        what_ = hasMessage_ ? std::string(name_) + ": " + message_ : std::string(name_);
        traceThrowable(what_);
    }
    const char* name_;
    std::string message_;
    bool hasMessage_;
    std::string what_;
};

#define RT4_DECLARE_EXCEPTION(Name, Base)                                   \
    class Name : public Base {                                              \
    public:                                                                 \
        Name() : Base(#Name, 0) {}                                          \
        explicit Name(const std::string& m) : Base(#Name, &m) {}            \
    protected:                                                              \
        Name(const char* n, const std::string* m) : Base(n, m) {}           \
    };

RT4_DECLARE_EXCEPTION(Exception, Throwable)
RT4_DECLARE_EXCEPTION(Error, Throwable)
RT4_DECLARE_EXCEPTION(OutOfMemoryError, Error)
RT4_DECLARE_EXCEPTION(InternalError, Error)
RT4_DECLARE_EXCEPTION(RuntimeException, Exception)
RT4_DECLARE_EXCEPTION(NullPointerException, RuntimeException)
RT4_DECLARE_EXCEPTION(IndexOutOfBoundsException, RuntimeException)
RT4_DECLARE_EXCEPTION(ArrayIndexOutOfBoundsException, IndexOutOfBoundsException)
RT4_DECLARE_EXCEPTION(NegativeArraySizeException, RuntimeException)
RT4_DECLARE_EXCEPTION(ArithmeticException, RuntimeException)
RT4_DECLARE_EXCEPTION(IllegalArgumentException, RuntimeException)
RT4_DECLARE_EXCEPTION(NumberFormatException, IllegalArgumentException)
RT4_DECLARE_EXCEPTION(IllegalStateException, RuntimeException)
RT4_DECLARE_EXCEPTION(IllegalMonitorStateException, RuntimeException)
RT4_DECLARE_EXCEPTION(ClassCastException, RuntimeException)
RT4_DECLARE_EXCEPTION(SecurityException, RuntimeException)
RT4_DECLARE_EXCEPTION(ClassNotFoundException, Exception)
RT4_DECLARE_EXCEPTION(IOException, Exception)
RT4_DECLARE_EXCEPTION(EOFException, IOException)
RT4_DECLARE_EXCEPTION(InterruptedException, Exception)
RT4_DECLARE_EXCEPTION(DataFormatException, Exception)
RT4_DECLARE_EXCEPTION(BufferOverflowException, RuntimeException)
RT4_DECLARE_EXCEPTION(BufferUnderflowException, RuntimeException)

// Thrown by every generated stub that has not been hand-ported yet.
RT4_DECLARE_EXCEPTION(NotPorted, Error)

#undef RT4_DECLARE_EXCEPTION

} // namespace jvm

#define RT4_NOT_PORTED(where) throw ::jvm::NotPorted(where)

namespace jvm {
// Throwable.printStackTrace(): writes toString() to stderr (there is no stack to print).
void printStackTrace(const Throwable& t);
} // namespace jvm

#endif
