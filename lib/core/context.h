#pragma once

#include <map>

#include <QMetaType>
#include <QVariant>

#include "definitions.h"
#include "optional.hpp"
#include "user.h"

struct Context {
    Id requestId;
    nonstd::optional<User> userInfo;
    std::map<QString, QVariant> state;
};

Q_DECLARE_METATYPE(ContextPtr)
