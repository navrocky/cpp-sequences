#pragma once

#include <lib/core/config.h>

Core::ConfigNode loadConfig(const Core::ConfigValueProvidersPtr& providers, const QString& fileName);
