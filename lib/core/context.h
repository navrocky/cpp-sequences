#pragma once

#include <map>
#include <optional>

#include <QMetaType>
#include <QVariant>

#include "definitions.h"
#include "request_id.h"
#include "user.h"

class QDebug;

/// Контекст выполнения запроса. Генерируется при поступлении входящего запроса, либо при инициализации фоновой задачи.
/// Пробрасывается вглубь всех вызовов фукнций. Содержит различную информацию о прохождении запроса.
struct Context {
    /// Уникальный идентификатор запроса. Генерируется либо берется из входящего запроса.
    Core::RequestId requestId;
    /// Информация о пользователе, произведшем запрос, если он идентифицирован
    std::optional<User> userInfo;
    /// Дополнительная информация, которую можно прикрепить в контекст по ходу обработки запроса. Тут может быть
    /// кэширование, какие-то значения, которые потом можно получить в других частях кода по ходу отработки запроса.
    std::map<QString, QVariant> state;
    /// Признак внутренней инициации запроса. При этом могут не проверяться права доступа.
    bool internalCall = false;
    /// Пропустить запись в журнал аудита
    bool skipAuditLog = false;
};

/// Инициация контекста внутреннего запроса.
ContextPtr createInternalCtx(const ContextPtr& ctx);

Q_DECLARE_METATYPE(ContextPtr)

QDebug operator<<(QDebug d, const ContextPtr& ctx);
