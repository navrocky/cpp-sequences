#pragma once

#include <map>
#include <optional>

#include <QMetaType>
#include <QVariant>

#include "definitions.h"
#include "user.h"

class QDebug;

struct Context {
    Id requestId;
    std::optional<User> userInfo;
    std::map<QString, QVariant> state;
    bool internalCall = false;
};

ContextPtr createInternalCtx(const ContextPtr& ctx);

Q_DECLARE_METATYPE(ContextPtr)

QDebug operator<<(QDebug d, const ContextPtr& ctx);
