#pragma once

#include <vector>

#include <QString>

namespace Crypto {

struct PEMItem {
    QString type;
    QByteArray body;
};

/// Разбор и сериализация данных в PEM формате
class PEMParser {
public:
    /// Разбор бинарных данных в PEM структуры
    static std::vector<PEMItem> parse(const QByteArray& data);

    /// Сериализация PEM структур в бинарные данные
    static QByteArray write(const std::vector<PEMItem>& items);
};

}
