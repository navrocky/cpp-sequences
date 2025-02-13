#include "digest.h"

#include <cpcsp/WinCryptEx.h>

#include <lib/core/exception.h>
#include <lib/core/finalize.h>
#include <lib/core/unreacheable.h>

#include "mutex.h"
#include "tools.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

namespace {

/// Обобщенная реализация вычисления хэш-функции
/// @param provType тип крипто провайдера
/// @param algId идентификатор алгоритма вычисления хэш-фукнции
/// @param data данные для вычисления
Data calcDigestImpl(DWORD provType, ALG_ID algId, const Data& data)
{
    HCRYPTPROV hProv;
    HCRYPTHASH hHash;

    // открытие пустого крипто-контекста
    if (!CryptAcquireContext(&hProv, nullptr, nullptr, provType, CRYPT_VERIFYCONTEXT | CRYPT_SILENT))
        throw CPCSPException("<dec4d9ea> CryptAcquireContext failed");
    finalize { CryptReleaseContext(hProv, 0); };

    // создание объекта вычисления хэш-функции
    if (!CryptCreateHash(hProv, algId, 0, 0, &hHash))
        throw CPCSPException("<5d934602> CryptCreateHash failed");
    finalize { CryptDestroyHash(hHash); };

    // загрузка данных в объект вычисления хэш-функции
    if (!CryptHashData(hHash, (const BYTE*)(data.data()), data.size(), 0))
        throw CPCSPException("<198a99d1> CryptHashData failed");

    size_t digestSize;
    DWORD dataLen = sizeof(digestSize);

    // получение размера результата
    if (!CryptGetHashParam(hHash, HP_HASHSIZE, (BYTE*)(&digestSize), &dataLen, 0))
        throw CPCSPException("<f799421c> CryptGetHashParam failed");

    // получение тела результата ранее полученного размера
    Data digest(digestSize, 0);
    dataLen = digestSize;
    if (!CryptGetHashParam(hHash, HP_HASHVAL, (BYTE*)(digest.data()), &dataLen, 0))
        throw CPCSPException("<4e672403> CryptGetHashParam failed");
    return digest;
}

}

Digest::Digest(Opts&& opts)
    : opts(std::move(opts))
{
}

Data Digest::calc(const ContextPtr& ctx, Crypto::Digest::Algorithm algorithm, const Data& data) const
{
    auto lock = opts.mutex->getLock();
    // вычисляем хэш используя указанный алгоритм
    switch (algorithm) {
        case Crypto::Digest::Algorithm::GOST_3411_2012_256:
            return calcDigestImpl(PROV_GOST_2012_256, CALG_GR3411_2012_256, data);
        case Crypto::Digest::Algorithm::GOST_3411_2012_512:
            return calcDigestImpl(PROV_GOST_2012_512, CALG_GR3411_2012_512, data);
        case Crypto::Digest::Algorithm::SHA1:
            return calcDigestImpl(PROV_GOST_2012_512, CALG_SHA1, data);
    }
    std::unreachable();
}

}
}
}
