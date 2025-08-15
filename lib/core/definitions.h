#pragma once

#include "pointers.h"

DEFINE_STRUCT_POINTER(Context)

namespace Core {

DEFINE_CLASS_POINTER(CommandLineOptions)
DEFINE_CLASS_POINTER(IdGenerator)
DEFINE_CLASS_POINTER(HttpClient)
DEFINE_CLASS_POINTER(SyncHttpClient)
DEFINE_CLASS_POINTER(RequestsWatchDog)

}
