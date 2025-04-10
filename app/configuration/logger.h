#pragma once

#include <memory>

#include <lib/core/config.h>
#include <lib/core/options.h>

namespace Configuration {

class Logger {
public:
    Logger();

    void applyConfig(const Core::Options& opts);

private:
    void init();

    struct Impl;
    std::shared_ptr<Impl> d;
};

}
