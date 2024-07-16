#pragma once

#include <map>
#include <optional>

#include <QMetaType>
#include <QVariant>

#include "definitions.h"
#include "user.h"

struct Context {
    Id requestId;
    std::optional<User> userInfo;
    std::map<QString, QVariant> state;
};

Q_DECLARE_METATYPE(ContextPtr)
