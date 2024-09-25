#pragma once

#include <lib/core/pointers.h>

namespace DB {

DEFINE_CLASS_POINTER(Connection);
DEFINE_CLASS_POINTER(ROTransaction);
DEFINE_CLASS_POINTER(RWTransaction);

}
