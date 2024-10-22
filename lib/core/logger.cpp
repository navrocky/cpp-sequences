#include "logger.h"

#include <QRegularExpression>

#include "std_tools.h"
#include "qstring_tools.h"

namespace Core {

Q_GLOBAL_STATIC_WITH_ARGS(QRegularExpression, CLEAN_VAR_RX, ("(\\.|->)([a-zA-Z0-9]+)$"))

QString cleanVarName(const QString& fullVarName)
{
    auto m = CLEAN_VAR_RX->match(fullVarName);
    if (!m.hasMatch())
        return fullVarName;
    return m.captured(2);
}

void logInit(const Logger& logger, QString uid, const std::vector<std::pair<QString, QVariant>>& vars)
{
    if (!logger().isDebugEnabled())
        return;

    auto l = QMessageLogger(QT_MESSAGELOG_FILE, QT_MESSAGELOG_LINE, QT_MESSAGELOG_FUNC, logger().categoryName())
                 .debug()
                 .noquote()
                 .nospace();

    l << uid;

    if (vars.empty()) {
        l << " Initialized";
    } else {
        l << " Initialized: " << logVars(vars);
    }
}

QDebug operator<<(QDebug d, const LoggedVars& vars)
{
    return d << (vars.vars >> mapToVector([](auto p) {
        return QString("%1=%2").arg(cleanVarName(p.first), p.second >> toQString());
    }) >> joinToString(", "));
}

QDebug operator<<(QDebug d, const LoggedObject& vars) { return d << vars.name << " {" << logVars(vars.vars) << "}"; };
}
