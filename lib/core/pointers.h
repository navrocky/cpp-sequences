#pragma once

#include <memory>

#define DEFINE_CLASS_POINTER(name) \
    class name;                    \
    using name##Ptr = std::shared_ptr<name>;
