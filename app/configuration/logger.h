#pragma once

#include <memory>

#include <lib/core/options.h>
#include <lib/core/config.h>

namespace Configuration {

class Logger {
public:
    Logger();

    void applyConfig(const Core::Options& opts);

private:
    struct Impl;
    std::shared_ptr<Impl> d;
};

}
