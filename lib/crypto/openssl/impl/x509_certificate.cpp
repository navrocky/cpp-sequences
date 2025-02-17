#include "x509_certificate.h"

#include <openssl/asn1.h>
#include <openssl/asn1t.h>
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

X509Certificate::~X509Certificate() { X509_free(cert); }

X509CertificatePtr X509Certificate::readPEM(const QByteArray& data, const QString& name)
{
    auto bio = bioFromData(data);
    auto x509 = PEM_read_bio_X509(*bio, nullptr, nullptr, nullptr);
    if (!x509)
        throw OpenSSLException(QString("<8f3ed3c0> Reading certificate failed: %1").arg(name));
    return std::make_shared<X509Certificate>(x509);
}

X509CertificatePtr X509Certificate::readDER(const QByteArray& data)
{
    auto p = (const unsigned char*)data.data();
    auto x509 = d2i_X509(nullptr, &p, data.size());
    if (!x509)
        throw OpenSSLException("<6b5ee18a> Reading DER certificate failed");
    return std::make_shared<X509Certificate>(x509);
}

bool X509Certificate::isPEMCert(const QByteArray& data)
{
    auto bio = bioFromData(data);
    auto x509 = PEM_read_bio_X509(*bio, nullptr, nullptr, nullptr);
    if (!x509)
        return false;
    X509_free(x509);
    return true;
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

std::optional<QByteArray> X509Certificate::tryReadPEMDataByName(const ConfigPtr& config, const QString& name)
{
    auto keyPath = QDir(QDir(config->keysDir).absoluteFilePath(name)).absoluteFilePath("cert.pem");

    if (!QFileInfo::exists(keyPath))
        return std::nullopt;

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

Q_GLOBAL_STATIC_WITH_ARGS(QRegularExpression, rx, ("/(\\w+)="));

QString getX509NameString(X509_NAME* name)
{
    char buf[1024];
    X509_NAME_oneline(name, buf, sizeof(buf));
    auto s = QString::fromUtf8(buf);

    // replace "/[A-Z]=" to ", [A-Z]=" for compatibility with CryptoPro subject format
    while (true) {
        auto m = rx->match(s);
        if (!m.hasMatch())
            break;
        auto start = m.capturedStart(0);
        s.replace(start, m.capturedLength(0), QString(start == 0 ? "%1=" : ", %1=").arg(m.captured(1)));
    }
    return s;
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

#if OPENSSL_VERSION_NUMBER < 0x10101000

static const QRegularExpression timeRx(
    "^([0-9]{2}|[0-9]{4})([0-9]{2})([0-9]{2})([0-9]{2})([0-9]{2})([0-9]{2})((Z)|([+-][0-9]{4}))$");

int toInt(const QString& s, int min, int max)
{
    bool ok;
    auto i = s.toInt(&ok);
    if (!ok)
        throw Core::IllegalArgumentException("<0ef3de8e> Cannot convert string to integer");
    if (i < min)
        throw Core::IllegalArgumentException("<5d91f528> Value less than allowed minimum");
    if (i > max)
        throw Core::IllegalArgumentException("<206bd6bd> Value greater than allowed maximum");
    return i;
}

QDateTime asn1TimeToDateTime(const ASN1_TIME* asn1Time)
{
    auto dateTime = QString::fromUtf8((const char*)asn1Time->data);
    try {
        auto m = timeRx.match(dateTime);
        if (!m.hasMatch())
            Core::IllegalArgumentException("<d47ccc3d> Unsupported ASN1 time format");

        auto yearStr = m.captured(1);
        int year;
        if (yearStr.length() == 2) {
            year = toInt(yearStr, 0, 99);
            year += year < 70 ? 2000 : 1900;
        } else if (yearStr.length() == 4) {
            year = toInt(yearStr, 0, 3000);
        } else {
            throw Core::IllegalArgumentException("<7d3f4c50>");
        }

        auto month = toInt(m.captured(2), 1, 12);
        auto day = toInt(m.captured(3), 1, 31);
        auto hour = toInt(m.captured(4), 0, 23);
        auto minute = toInt(m.captured(5), 0, 59);
        auto second = toInt(m.captured(6), 0, 59);
        auto gmtStr = m.captured(8);
        auto offsetStr = m.captured(9);

        int offset;
        if (!offsetStr.isEmpty())
            offset = toInt(offsetStr, -2400, 2400) * 60;
        else if (!gmtStr.isEmpty())
            offset = 0;
        else
            throw Core::IllegalArgumentException("<c7c7435d>");

        auto date = QDate(year, month, day);
        auto time = QTime(hour, minute, second);

        return QDateTime(date, time, Qt::TimeSpec::UTC, offset);
    } catch (...) {
        std::throw_with_nested(Core::IllegalArgumentException(
            QString("<9018e07f> Cannot convert ASN time to QDateTime: %1").arg(dateTime)));
    }
}

#else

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

#endif

QDateTime X509Certificate::notBefore() const { return asn1TimeToDateTime(X509_get0_notBefore(cert)); }

QDateTime X509Certificate::notAfter() const { return asn1TimeToDateTime(X509_get0_notAfter(cert)); }

}
}
}
