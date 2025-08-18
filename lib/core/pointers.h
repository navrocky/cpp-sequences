#pragma once

#include <memory>

#include "not_null.h"

/// Предобъявляет класс или структуру с указанным именем, также определяет набор умных указателей для этого типа
#define DEFINE_POINTER(type, name)                   \
    type name;                                       \
    using name##Ptr = NullablePtr<name>;             \
    using name##ConstPtr = NullablePtr<const name>;  \
    using name##NNPtr = NotNullPtr<name>;            \
    using name##NNConstPtr = NotNullPtr<const name>; \
    using name##WeakPtr = std::weak_ptr<name>;

#define DEFINE_CLASS_POINTER(name) DEFINE_POINTER(class, name)

#define DEFINE_STRUCT_POINTER(name) DEFINE_POINTER(struct, name)
