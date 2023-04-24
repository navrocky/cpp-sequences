#include "x509_certificate.h"

#include <openssl/asn1.h>
#include <openssl/pem.h>

#include <QDir>
#include <QRegularExpression>
#include <QTimeZone>

#include <lib/core/finalize.h>

#include "openssl_exception.h"
#include "qdatetime.h"
#include "tools.h"

namespace Crypto {
namespace OpenSSL {
namespace Impl {

X509Certificate::X509Certificate(X509* cert)
    : cert(cert)
{
}

X509CertificatePtr X509Certificate::readPEM(const QByteArray& data, const QString& name)
{
    auto bio = bioFromData(data);
    auto pkey = PEM_read_bio_X509(*bio, nullptr, nullptr, nullptr);
    if (!pkey)
        throw OpenSSLException(QString("<8f3ed3c0> Reading certificate failed: %1").arg(name));
    return std::make_shared<X509Certificate>(pkey);
}

QByteArray X509Certificate::getBody() const
{
    auto size = i2d_X509(cert, nullptr);
    if (size < 0)
        throw OpenSSLException("<7ce598bc> i2d_X509 failed");
    QByteArray result(size, 0);
    auto buf = (unsigned char*)result.data();
    if (i2d_X509(cert, &buf) < 0)
        throw OpenSSLException("<a634b3dc> i2d_X509 failed");
    return result;
}

X509CertificatePtr X509Certificate::readByName(const ConfigPtr& config, const QString& name)
{
    auto data = readPEMDataByName(config, name);
    return readPEM(data, name);
}

QByteArray X509Certificate::readPEMDataByName(const ConfigPtr& config, const QString& name)
{
    auto keyPath = QDir(QDir(config->keysDir).absoluteFilePath(name)).absoluteFilePath("cert.pem");

    if (!QFileInfo::exists(keyPath))
        throw Core::NotFoundException(QString("<c3fc1c4c> Cannot find certificate for name: %1").arg(name));

    QFile f(keyPath);
    if (!f.open(QFile::ReadOnly))
        throw Core::InternalErrorException(QString("<724c0e00> Cannot read certificate: %1").arg(keyPath));

    return f.readAll();
}

QString X509Certificate::getSignAlgOid() const
{
    const X509_ALGOR* alg;
    X509_get0_signature(nullptr, &alg, cert);
    auto size = OBJ_obj2txt(nullptr, 0, alg->algorithm, 1);
    if (size < 0)
        throw OpenSSLException("<2021d46a> OBJ_obj2txt failed");
    QByteArray data(size, 0);
    if (OBJ_obj2txt(data.data(), data.size() + 1, alg->algorithm, 1) < 0)
        throw OpenSSLException("<a051fa6f> OBJ_obj2txt failed");
    return QString::fromUtf8(data);
}

PublicKeyPtr X509Certificate::getPublicKey() const
{
    auto key = X509_get_pubkey(cert);
    if (!key)
        throw OpenSSLException("<f5324f60> Cannot get public key");
    return std::make_shared<PublicKey>(key);
}

Q_GLOBAL_STATIC_WITH_ARGS(QRegularExpression, rx, ("/[A-Z]+="));

QString getX509NameString(X509_NAME* name)
{
    char buf[1024];
    X509_NAME_oneline(name, buf, sizeof(buf));
    auto s = QString::fromUtf8(buf);

    // replace "/[A-Z]=" to ", " for compatibility with CryptoPro subject RDN format
    auto sl = s.split(*rx, Qt::SkipEmptyParts);
    return sl.join(", ");
}

QString X509Certificate::getSubject() const
{
    auto subject = X509_get_subject_name(cert);
    if (!subject)
        throw OpenSSLException("<8fa42837> X509_get_subject_name failed");
    return getX509NameString(subject);
}

QString X509Certificate::getIssuer() const
{
    auto issuer = X509_get_issuer_name(cert);
    if (!issuer)
        throw OpenSSLException("<3714de64> X509_get_issuer_name failed");
    return getX509NameString(issuer);
}

QByteArray X509Certificate::getSerial() const
{
    auto serial = X509_get_serialNumber(cert);
    if (!serial)
        throw OpenSSLException("<4f00f177> X509_get_serialNumber failed");
    return QByteArray((char*)serial->data, serial->length);
}

QDateTime asn1TimeToDateTime(const ASN1_TIME* asn1Time)
{
    tm tm;
    check(ASN1_TIME_to_tm(asn1Time, &tm), "<c071bd38> ASN1_TIME_to_tm");

    auto date = QDate(tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
    auto time = QTime(tm.tm_hour, tm.tm_min, tm.tm_sec);

    if (tm.tm_gmtoff == 0)
        return QDateTime(date, time, Qt::TimeSpec::UTC);
    else
        return QDateTime(date, time, QTimeZone(tm.tm_gmtoff));
}

QDateTime X509Certificate::notBefore() const { return asn1TimeToDateTime(X509_get0_notBefore(cert)); }

QDateTime X509Certificate::notAfter() const { return asn1TimeToDateTime(X509_get0_notAfter(cert)); }

}
}
}
