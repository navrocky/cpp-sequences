#pragma once

#include <QDateTime>
#include <QString>

#include <lib/core/definitions.h>

namespace Crypto {

/// Часть расшифровки имени X500 (C=Russia, S=Moskovskaja obl..., OU=...)
struct X500NamePart {
    /// OID идентификатор поля
    QString oid;
    /// Имя поля
    QString name;
    /// Значение поля
    QString value;
};
using X500Name = std::vector<X500NamePart>;

/// Получение информация о сертификате
class CertInfoFetcher {
public:
    /// Информация о сертификате
    struct Info {
        /// OID алгоритма подписи
        QString signatureAlgOid;
        /// Дата и время начала валидности сертификата
        QDateTime notBefore;
        /// Дата и время окончания валидности сертификата
        QDateTime notAfter;
        /// Субъект
        QString subject;
        /// Расшифрованное имя субъекта
        X500Name subjectName;
        /// Строка издателя
        QString issuer;
        /// Расшифрованная строка издателя
        X500Name issuerName;
        /// Серийный номер
        QByteArray serial;
        /// Тело сертификата
        QByteArray body;
        /// Требуется ввод ПИН-кода для доступа
        bool hasPin = false;

        bool operator==(const Info& other) const;
    };

    virtual ~CertInfoFetcher() { }

    /// Получить информацию о сертификате
    virtual Info get(const ContextPtr& ctx, const QString& certAlias) const = 0;
    /// Получить информацию из переданного сертификата
    virtual Info getByData(const ContextPtr& ctx, const QByteArray& cert) const = 0;
};

}
