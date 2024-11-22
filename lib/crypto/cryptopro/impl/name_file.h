#pragma once

#include <QByteArray>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

/// Работа с данными файла name.key
class NameFile {
public:
    NameFile(const QByteArray& data);

    /// Получение имени ключевого контейнера
    QString getName() const;
    /// Изменение имени  ключевого контейнера
    void setName(const QString& name);

    /// Данные файла
    const QByteArray& getData() const { return data; }

private:
    QByteArray data;
};

}
}
}
