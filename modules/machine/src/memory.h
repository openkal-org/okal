#pragma once
#include <openkal/types.h>

namespace base {

// A range nothing else uses, as the kernel reaches it.
void add_memory(kal_uintptr begin, kal_uintptr end);

}  // namespace base
