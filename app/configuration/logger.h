#pragma once

#include <memory>

#include <common/options.h>
#include <lib/core/config.h>

namespace Configuration {

class Logger {
public:
    Logger();

    void applyConfig(const Options& opts);

private:
    struct Impl;
    std::shared_ptr<Impl> d;
};

}
