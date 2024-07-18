#pragma once

#include <vector>

#include <QString>

namespace Crypto {

struct PEMItem {
    QString type;
    QByteArray body;
};

class PEMParser {
public:
    static std::vector<PEMItem> parse(const QByteArray& data);
    static QByteArray write(const std::vector<PEMItem>& items);
};

}
