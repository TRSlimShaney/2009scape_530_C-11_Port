// Everything generated rt4 code needs from the Java runtime shim.
#ifndef RT4_JVM_JVM_H
#define RT4_JVM_JVM_H

#include <atomic>
#include <limits>
#include "Exceptions.h"
#include "JArray.h"
#include "JFile.h"
#include "Inflater.h"
#include "JObject.h"
#include "JRandom.h"
#include "JString.h"
#include "JSystem.h"
#include "Monitor.h"
#include "Ref.h"
#include "jmath.h"
#include "jtypes.h"

namespace jvm {

// Tag for the "construct without running Java constructor code" constructors
// that java2cpp adds to a base class when stubbed subclass constructors need
// one. They leave every field zeroed. Remove each once the real chain is ported.
struct Uninit {};

} // namespace jvm

// The game's code uses these all the time, so it gets them without the prefix.
namespace rt4 {
using jvm::Ref;
using jvm::JArray;
using jvm::Borrowed;
using jvm::jnew;
using jvm::jcast;
using jvm::instanceOf;
using jvm::newArray2D;
using jvm::newArray3D;
} // namespace rt4

#endif
