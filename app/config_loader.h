#pragma once

#include <lib/core/config.h>

Core::Config loadConfig(const QString& fileName);

bool getOption(const Core::Config& config, const char* name, QString& outValue);
