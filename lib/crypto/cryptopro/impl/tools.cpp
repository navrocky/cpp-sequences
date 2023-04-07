#include "tools.h"

#include <QTextCodec>

#include <cpcsp/CSP_WinDef.h>
#include <cpcsp/WinCryptEx.h>

#include <lib/core/finalize.h>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

QString getLastErrorMsg()
{
    auto errorCode = GetLastError();
    LPVOID lpMsgBuf;
    FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr,
        errorCode, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), (LPTSTR)&lpMsgBuf, 0, nullptr);
    finalize { LocalFree(lpMsgBuf); };

    QTextCodec* codec = QTextCodec::codecForName("CP1251");
    return codec->toUnicode((const char*)lpMsgBuf).trimmed();
}

CPCSPException::CPCSPException(const QString& type, const QString& msg)
    : Core::Exception(type, QString("%1: %2 (%3)").arg(msg, getLastErrorMsg()).arg(GetLastError()))
{
}

QString getContainerName(const QString& keyStore, const QString& certAlias)
{
    return QString("\\\\.\\%1\\%2").arg(keyStore, certAlias);
}

Wrapper<HCRYPTPROV> createContext(const ConfigPtr& config, const QString& certAlias)
{
    // By now provType seems to be ignored by CryptoPro, so for example we can open a container with GOST_2012_256 keys
    // by PROV_RSA_AES provider
    auto provType = PROV_GOST_2012_256;

    auto key = config->getKey(certAlias);

    HCRYPTPROV hProv;
    auto name = getContainerName(config->keyStore, certAlias).toUtf8();

    if (!CryptAcquireContext(&hProv, name.data(), nullptr, provType, 0)) {
        QString type = Core::StdError::InternalError;
        switch (GetLastError()) {
            case 2148073494:
                type = Core::StdError::ObjectNotFound;
                break;
        }
        throw CPCSPException(type, "<84a00695> Cannot acquire context");
    }

    auto wrapped = wrap(hProv, [](const auto& h) { CryptReleaseContext(h, 0); });

    if (key) {
        auto pin = key->pin.toUtf8();
        CryptSetProvParam(hProv, PP_SIGNATURE_PIN, (const BYTE*)pin.data(), 0);
    }

    return wrapped;
}

}
}
}
