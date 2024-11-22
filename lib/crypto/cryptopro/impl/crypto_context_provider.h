#pragma once

#include <QString>

#include <cpcsp/CSP_WinCrypt.h>
#include <cpcsp/WinCryptEx.h>

#include <lib/core/context.h>
#include <lib/core/exception.h>
#include <lib/core/required_ptr.h>
#include <lib/core/thread_cache.h>
#include <lib/core/wrapper.h>

#include "../../definitions.h"
#include "../../key_containers.h"
#include "definitions.h"
#include "tools.h"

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
};

/// Класс отвечающий за открытие крипто-контекста
class CryptoContextProvider : public QObject {
    Q_OBJECT
public:
    struct Opts {
        /// Конфигурация крипто-провайдера
        ConfigPtr config;
        /// Поставщик ключевых контейнеров по запросу крипто провайдера
        KeyContainerProviderNNPtr keyContainerProvider;
        /// Хранилище файлов ключевых контейнеров в системных папках КриптоПРО CSP
        KeyContainersFileStoreNNPtr store;
        /// Список извлекаемых контейнеров
        RemovableKeyContainersPtr removableKeyContainers;
    };

    CryptoContextProvider(const Opts& opts);

    /// Открытие ключевого контейнера по имени, псевдониму или ID и получение его крипто-контекста
    CryptoContext openByName(const ContextPtr& ctx, const QString& keyName);
    /// Открытие пустого крипто-контекста
    CryptoContext openEmpty();

    /// Сброс закэшированного крипто-контекста по имени, псевдониму или ID
    void resetCachedContext(const QString& keyName);

private:
    void removableKCListChanged(
        std::vector<Crypto::RemovableKeyContainer> added, std::vector<RemovableKeyContainer> removed);
    CryptoContext openByNameImpl(const ContextPtr& ctx, const QString& keyName);
    bool isCacheUsed() const;

    Opts opts;
    Core::ThreadCache<QString, CryptoContext> providerInfoCache;
};

/// Выполнение блока кода с использованием указанного крипто-контекста. В случае ошибки выполнения сбрасывается кэш
/// крипто-контекста. Ошибка может возникнуть при извлечении ключевого носителя, тогда закешированные крипто-контексты
/// становятся невалидными, очистка кэша помогает обработать эту ситуацию
template <typename Block, typename Result = typename std::invoke_result<Block>::type>
Result handleCSPErrorAndResetCache(
    const CryptoContextProviderNNPtr& cryptoContextProvider, const QString& keyName, Block&& block)
{
    try {
        return block();
    } catch (const CPCSPException& e) {
        cryptoContextProvider->resetCachedContext(keyName);
        throw e;
    }
}

}
}
}
