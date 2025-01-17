#include "tools.h"

#include <QDateTime>

#include <openssl/objects.h>

#include "openssl_exception.h"
#include "x509_certificate.h"

namespace Crypto {
namespace OpenSSL {
namespace Impl {

void validOpenSSLNamesCallback(const OBJ_NAME* obj, void* arg)
{
    auto sl = static_cast<QStringList*>(arg);
    sl->append(obj->name);
}

QStringList validOpenSSLNames(int type)
{
    QStringList sl;
    OBJ_NAME_do_all(type, validOpenSSLNamesCallback, &sl);
    return sl;
}

void check(int result, const QString& operation)
{
    if (result != 1)
        throw OpenSSLException(QString("%1 failed").arg(operation));
}

Wrapper<BIO*> bioFromData(const QByteArray& data)
{
    auto bio = BIO_new_mem_buf(data.data(), data.size());
    if (!bio)
        throw OpenSSLException("<7341a930> BIO_new_mem_buf failed");
    return wrap(bio, [](auto b) { BIO_free(b); });
}

void checkCertificateValidityPeriod(const X509CertificatePtr& cert)
{
    auto now = QDateTime::currentDateTime();
    auto notAfter = cert->notAfter();
    auto notBefore = cert->notBefore();

    if (now < notBefore)
        throw Core::InternalErrorException(
            QObject::tr("<25001ad0> Certificate is not valid yet (not before %1)").arg(notBefore.toString()));
    if (now > notAfter)
        throw Core::InternalErrorException(
            QObject::tr("<5c2333c5> Certificate already invalid (not after %1)").arg(notAfter.toString()));
}

}
}
}
