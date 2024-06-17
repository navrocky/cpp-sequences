#pragma once

#include <memory>

#include "types.h"

namespace Core {

class IdGenerator {
public:
    virtual ~IdGenerator() { }
    virtual Id generate() const = 0;
};

using IdGeneratorPtr = std::shared_ptr<IdGenerator>;

class UuidIdGenerator : public IdGenerator {
public:
    Id generate() const override;
};

}
