#pragma once

#include <optional>

#include <QString>

#define DEFINE_OPT_TYPE(type) using Opt##type = std::optional<type>;

DEFINE_OPT_TYPE(int)
DEFINE_OPT_TYPE(bool)
DEFINE_OPT_TYPE(QString)
using Id = QString;
DEFINE_OPT_TYPE(Id)
