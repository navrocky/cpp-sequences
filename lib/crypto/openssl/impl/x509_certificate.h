#pragma once

#include <openssl/ossl_typ.h>

#include <lib/core/optional.hpp>

#include "config.h"
#include "definitions.h"
#include "public_key.h"

namespace Crypto {
namespace OpenSSL {
namespace Impl {

class X509Certificate {
public:
    X509Certificate(X509* cert);
    ~X509Certificate();

    static nonstd::optional<QByteArray> tryReadPEMDataByName(const ConfigPtr& config, const QString& name);
    static X509CertificatePtr readPEM(const QByteArray& data, const QString& name);
    static X509CertificatePtr readDER(const QByteArray& data);

    X509* getCert() const { return cert; }

    static bool isPEMCert(const QByteArray& data);

    QByteArray getBody() const;
    QString getSignAlgOid() const;
    PublicKeyPtr getPublicKey() const;
    QString getSubject() const;
    QString getIssuer() const;
    QByteArray getSerial() const;
    QDateTime notBefore() const;
    QDateTime notAfter() const;

private:
    X509* cert;
};

}
}
}
