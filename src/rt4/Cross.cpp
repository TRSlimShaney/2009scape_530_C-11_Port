#include "rt4/Cross.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

int Cross::type = 0;
int Cross::milliseconds = 0;
int Cross::y = 0;
int Cross::x = 0;

Cross::Cross() {
}

Cross::~Cross() {
}

} // namespace rt4
