#include "tools.h"

#include <QTextCodec>

#include <cpcsp/CSP_WinDef.h>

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

CPCSPException::CPCSPException(const QString& msg)
    : Core::Exception(QString("%1: %2 (%3)").arg(msg, getLastErrorMsg()).arg(GetLastError()))
{
}

}
}
}
