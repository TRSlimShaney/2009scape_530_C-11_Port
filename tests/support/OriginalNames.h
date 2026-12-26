// The names that the errors have in the results of the original client.
#ifndef RT4_TESTS_ORIGINALNAMES_H
#define RT4_TESTS_ORIGINALNAMES_H

#include <new>
#include <string>

#include "core/Errors.h"

inline std::string originalName(const std::exception& error) {
    const auto is = [&error](const std::type_info& type) { return typeid(error) == type; };
    if (is(typeid(rt4::NullError))) return "NullPointerException";
    if (is(typeid(rt4::BoundsError))) return "ArrayIndexOutOfBoundsException";
    if (is(typeid(rt4::SizeError))) return "NegativeArraySizeException";
    if (is(typeid(rt4::DivisionError))) return "ArithmeticException";
    if (is(typeid(rt4::CastError))) return "ClassCastException";
    if (is(typeid(rt4::StateError))) return "IllegalStateException";
    if (is(typeid(rt4::ArgumentError))) return "IllegalArgumentException";
    if (is(typeid(rt4::NumberError))) return "NumberFormatException";
    if (is(typeid(rt4::IoError))) return "IOException";
    if (is(typeid(rt4::EndOfFile))) return "EOFException";
    if (is(typeid(rt4::Error))) return "RuntimeException";
    if (dynamic_cast<const std::bad_alloc*>(&error) != nullptr) return "OutOfMemoryError";
    return error.what();
}

#endif
