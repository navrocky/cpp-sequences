#include "key_containers_enumerator.h"

#include <cpcsp/CSP_WinCrypt.h>

#include <lib/core/exception.h>
#include <lib/core/finalize.h>

#include "tools.h"

using namespace Core;

namespace Crypto {
namespace CryptoPro {
namespace Impl {

std::vector<QString> KeyContainersEnumerator::enumNames(bool enumHardwareKeys)
{
    // Открытие крипто-контекста для перечисления
    HCRYPTPROV hProv = 0;
    if (!CryptAcquireContext(&hProv, nullptr, nullptr, DefaultProvType,
            CRYPT_VERIFYCONTEXT | (enumHardwareKeys ? CRYPT_MACHINE_KEYSET : 0) | CRYPT_SILENT))
        throw CPCSPException("<4eccbe7b> Cannot acquire context");
    finalize
    {
        if (!CryptReleaseContext(hProv, 0))
            throw CPCSPException("<e41d31ab>");
    };

    std::vector<QString> res;

    // Итерирование по списку крипто-контейнеров
    DWORD maxBufSize = 0;
    if (!CryptGetProvParam(hProv, PP_ENUMCONTAINERS, 0, &maxBufSize, CRYPT_FQCN | CRYPT_FIRST)) {
        auto error = GetLastError();
        if (error == ERROR_NO_MORE_ITEMS)
            return res;
        throw CPCSPException("<17158232> Cannot get name max buf size");
    }
    bool first = true;
    while (true) {
        std::vector<BYTE> buf(maxBufSize + 1, 0);
        DWORD size = buf.size();
        if (!CryptGetProvParam(
                hProv, PP_ENUMCONTAINERS, buf.data(), &size, CRYPT_FQCN | (first ? CRYPT_FIRST : CRYPT_NEXT))) {
            auto error = GetLastError();
            if (error == ERROR_NO_MORE_ITEMS)
                break;
            throw CPCSPException("<8ddfb9fe> Cannot enum containers");
        }
        first = false;
        auto key = QString::fromUtf8(reinterpret_cast<char*>(buf.data()));
        if (!enumHardwareKeys || !key.startsWith("\\\\.\\HDIMAGE\\", Qt::CaseInsensitive))
            res.push_back(key);
    }
    return res;
}
}
}
}
