#pragma once

#include <QString>

#include <cpcsp/CSP_WinCrypt.h>

#include <lib/core/types.h>
#include <lib/core/wrapper.h>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

/// Структура содержит информацию об открытом крипто-контексте
struct CryptoContext {
    /// Хэндл крипто-контекста
    Wrapper<HCRYPTPROV> hProv;
    /// Тип ключа (обмен или подпись)
    DWORD keySpec = AT_KEYEXCHANGE;
    /// Идентификатор ключевого контейнера в БД Signer
    Id certId;
    /// Имя ключевого контейнера
    QString certName;
    /// Полное имя контейнера (\\.\HDStore\key)
    QString fqcnName;
    /// ПИН код
    QString pin;
};

}
}
}
