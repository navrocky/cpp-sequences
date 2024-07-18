#include "pem_parser.h"

#include <QByteArray>
#include <QRegularExpression>

#include <lib/core/exception.h>

namespace Crypto {

Q_GLOBAL_STATIC_WITH_ARGS(QRegularExpression, PEM_START_RX, ("-----BEGIN (.+)-----"))
Q_GLOBAL_STATIC_WITH_ARGS(QRegularExpression, PEM_END_RX, ("-----END (.+)-----"))

std::vector<PEMItem> PEMParser::parse(const QByteArray& data)
{
    std::vector<PEMItem> result;

    auto lines = QString::fromUtf8(data).split("\n");

    QString base64;
    QString type;

    for (const QString& line : qAsConst(lines)) {
        if (type.isEmpty()) {
            auto m = PEM_START_RX->match(line);
            if (m.hasMatch())
                type = m.captured(1).trimmed();
        } else {
            auto m = PEM_END_RX->match(line);
            if (m.hasMatch()) {
                if (m.captured(1).trimmed() != type)
                    throw Core::IllegalArgumentException("<1233ee01> PEM type is not same at the end of item");
                result.push_back({
                    .type = type,
                    .body = QByteArray::fromBase64(base64.toUtf8()),
                });
                type = QString();
            } else {
                base64 += line.trimmed();
            }
        }
    }

    return result;
}

QByteArray PEMParser::write(const std::vector<PEMItem>& items)
{
    QStringList sl;
    for (const auto& item : items) {
        sl << QString("-----BEGIN %1-----").arg(item.type);
        auto base64 = item.body.toBase64();
        int i = 0;
        int portion = 64;
        while (true) {
            int d = qMin(portion, base64.size() - i);
            if (d == 0)
                break;
            sl << base64.mid(i, d);
            i += d;
        }
        sl << QString("-----END %1-----\n").arg(item.type);
    }
    return sl.join("\n").toLatin1();
}
}
