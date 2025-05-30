#pragma once

#include <memory>

#include <lib/config/config_node.h>

namespace Configuration {

class Logger {
public:
    Logger();

    void applyConfig(const Config::ConfigNode& rootNode);

private:
    void init();

    struct Impl;
    std::shared_ptr<Impl> d;
};

}
