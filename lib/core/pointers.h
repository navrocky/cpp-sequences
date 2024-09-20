#pragma once

#include <memory>

#include "not_null.h"

#define DEFINE_POINTER(type, name)       \
    type name;                           \
    using name##Ptr = NullablePtr<name>; \
    using name##NNPtr = NotNullPtr<name>;

#define DEFINE_CLASS_POINTER(name) DEFINE_POINTER(class, name)

#define DEFINE_STRUCT_POINTER(name) DEFINE_POINTER(struct, name)
