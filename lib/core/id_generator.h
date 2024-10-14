#pragma once

#include "types.h"

namespace Core {

class IdGenerator {
public:
    virtual ~IdGenerator() { }
    virtual Id generate() const = 0;
};

class UuidIdGenerator : public IdGenerator {
public:
    Id generate() const override;
};

}
