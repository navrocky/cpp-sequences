#pragma once

#include <QByteArray>

namespace XML {

class Smev3Transform {
public:
    QByteArray transform(const QByteArray& doc);
};

}
