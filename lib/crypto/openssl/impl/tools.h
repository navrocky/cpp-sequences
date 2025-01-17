#pragma once

#include <QStringList>

#include <openssl/ossl_typ.h>

#include <lib/core/wrapper.h>

#include "definitions.h"

namespace Crypto {
namespace OpenSSL {
namespace Impl {

// Valid types:
//     OBJ_NAME_TYPE_MD_METH
//     OBJ_NAME_TYPE_CIPHER_METH
//     OBJ_NAME_TYPE_PKEY_METH
//     OBJ_NAME_TYPE_COMP_METH
//     OBJ_NAME_TYPE_NUM
QStringList validOpenSSLNames(int type);

void check(int result, const QString& operation);

Wrapper<BIO*> bioFromData(const QByteArray& data);

/// Проверка валидности сертификата по текущей дате
void checkCertificateValidityPeriod(const X509CertificatePtr& cert);

}
}
}
