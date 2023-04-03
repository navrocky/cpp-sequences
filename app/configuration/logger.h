#pragma once

#include <memory>

#include <lib/core/config.h>

namespace Configuration {

class Logger {
public:
    Logger();

    void applyConfig(const Core::Config& config);

private:
    struct Impl;
    std::shared_ptr<Impl> d;
};

}
