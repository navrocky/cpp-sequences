#pragma once

#include <QByteArray>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

class NameFile {
public:
    NameFile(const QByteArray& data);

    QString getName() const;
    void setName(const QString& name);

    const QByteArray& getData() const { return data; }

private:
    QByteArray data;
};

}
}
}
