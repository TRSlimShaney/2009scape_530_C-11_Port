#include "core/ThreadUtils.h"

#include "platform/jext.h"

namespace rt4 {

void ThreadUtils::sleep(int64_t millis) { jext::java_lang_Thread::sleep(millis); }

} // namespace rt4
