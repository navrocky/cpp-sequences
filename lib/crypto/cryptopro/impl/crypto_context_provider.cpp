#include "crypto_context_provider.h"

#include <vector>

#include <QDebug>
#include <QLoggingCategory>
#include <QTextCodec>

#include <cpcsp/CSP_WinDef.h>

#include <lib/core/finalize.h>
#include <lib/core/parser_stream.h>

#include "config.h"
#include "key_containers_file_store.h"
#include "pin_blocker.h"
#include "removable_key_containers.h"

using namespace std;

namespace Crypto {
namespace CryptoPro {
namespace Impl {

namespace {
Q_LOGGING_CATEGORY(log, "Crypto::CryptoPro::Impl::CryptoContextProvider")

Q_GLOBAL_STATIC(PinBlocker, pinChecker)

/// Определение типа ключа (обмен, подпись) под открытому крипто-контейнеру
DWORD detectKeySpec(HCRYPTPROV prov)
{
    // TODO: Найти способ получить тип напрямую вызовом API
    HCRYPTKEY hKey;
    // Пытаемся получить ключ обмена, если не получается, значит это ключ подписи
    if (CryptGetUserKey(prov, AT_KEYEXCHANGE, &hKey)) {
        finalize { CryptDestroyKey(hKey); };
        return AT_KEYEXCHANGE;
    }
    return AT_SIGNATURE;
}

/// Открытие крипто-контейнера
/// @param pin - PIN код для открытия контейнера
/// @param keyName - имя контейнера
/// @param keyStore - имя хранилища контейнеров
/// @param removable - признак извлекаемого контейнера
/// @param certId - идентификатор контейнера, если есть
/// @param certName - имя контейнера
/// @param removableKeyContainers - менеджер списка извлекаемых контейнеров
CryptoContext openCryptoContext(const QString& pin, const QString& keyName, const QString& keyStore, bool removable,
    const Id& certId, const QString& certName, const RemovableKeyContainersPtr& removableKeyContainers)
{
    // Определение FQCN имени крипто-контейнера
    std::u32string name;
    if (removable) {
        QString originalName;
        if (removableKeyContainers) {
            // поиск полного имени извлекаемого контейнера по нормализованному имени
            auto rkc = std::static_pointer_cast<Impl::RemovableKeyContainers>(removableKeyContainers);
            originalName = rkc->findOriginalNameByNormalized(keyName);
        }
        name = (originalName.isEmpty() ? keyName : originalName).toStdU32String();
    } else {
        // для локально хранимых ключей получаем полное имя из имени хранилища и ключа
        name = getContainerPath(keyStore, keyName).toStdU32String();
    }

    static_assert(sizeof(name.c_str()[0]) == sizeof(wchar_t), "<0606bf17> wchar_t must be 4 byte size");

    CryptoContext cryptoCtx;
    // Открытие крипто-контейнера по имени (FQCN)
    HCRYPTPROV hProv;
    if (!CryptAcquireContextW(&hProv, (const wchar_t*)(name.c_str()), nullptr, DefaultProvType, CRYPT_SILENT)) {
        QString type = Core::StdError::InternalError;
        switch (GetLastError()) {
            // Код ошибки: контейнер не найден
            case 2148073494:
                type = Core::StdError::NotFound;
                break;
        }
        throw CPCSPException(type, QString("<84a00695> Cannot acquire context: keyName=%1").arg(keyName));
    }
    cryptoCtx.hProv = wrap(hProv, [](auto h) {
        if (!CryptReleaseContext(h, 0))
            throw CPCSPException("<d7a5e05c>");
    });

    // Проверка требований по наличию указания PIN кода
    auto pinInfo = getPinInfo(hProv);
    switch (pinInfo.type) {
        case CRYPT_PIN_CLEAR:
            // PIN код не требуется
            break;
        case CRYPT_PIN_PASSWD:
            // Требуется PIN код в виде пароля, проверяем, указан ли PIN код во входных параметрах
            if (pin.isEmpty())
                throw Core::IllegalArgumentException(
                    QString("<16d3c020> Password PIN required for crypto container: %1")
                        .arg(QString::fromStdU32String(name)));
            break;
        default:
            throw Core::IllegalArgumentException(QString("<8f176386> Unsupported PIN type: %1 in crypto container: %2")
                    .arg(pinInfo.type)
                    .arg(QString::fromStdU32String(name)));
    }

    cryptoCtx.keySpec = detectKeySpec(hProv);
    cryptoCtx.certId = certId;
    cryptoCtx.certName = certName;
    cryptoCtx.pin = pin;

    if (!pin.isEmpty()) {
        // Если при открытии контейнера получаем ошибку pin кода, то сайнер приостанавливает дальнейшую работу
        // с этим ключом до дальнейшего перезапуска. Эта блокировка необходима для того, чтобы не блокировались
        // аппатные ключи из-за исчерпания попыток ввода некорректного пин кода.
        if (pinChecker->isBlocked(keyName, pin)) {
            throw Core::InternalErrorException(QString("<76ee9d8e> Pin blocked for container \"%1\". "
                                                       "Please check your configuration and restart Signer.")
                    .arg(keyName));
        }

        // Устанавливаем PIN код в открытый крипто-контейнер
        auto pinData = pin.toUtf8();
        if (!CryptSetProvParam(hProv, PP_SIGNATURE_PIN, (const BYTE*)pinData.data(), 0)) {
            pinChecker->block(keyName, pin);
            throw CPCSPException(QString("<dd21c537> Cannot set pin: keyName=%1").arg(keyName));
        }
    }

    return cryptoCtx;
}
}

CryptoContextProvider::CryptoContextProvider(const Opts& opts)
    : opts(opts)
    , providerInfoCache(100)
{
    if (opts.removableKeyContainers) {
        // подписываемся на события изменения списка извлекаемых контейнеров
        connect(opts.removableKeyContainers.get(), &RemovableKeyContainers::listChanged, this,
            &CryptoContextProvider::removableKCListChanged);
    }
}

CryptoContext CryptoContextProvider::openByName(const ContextPtr& ctx, const QString& keyName)
{
    if (isCacheUsed()) {
        // в случае включенного кэширования, пытаемся взять открытый ключевой контейнер из кэш
        auto getFromCache = [&] {
            return providerInfoCache.get(keyName, [this, ctx](auto alias) { return openByNameImpl(ctx, alias); });
        };
        try {
            return getFromCache();
        } catch (const std::exception& e) {
            // в закэшированном контексте могут быть ошибки, например, ключ вынули вставили. Поэтому сбрасываем кэш и
            // пробуем ещё раз
            qCWarning(log).noquote() << "<61a2ac90> Cached context open error. Reset cache and try again. Error is:"
                                     << Core::exceptionToString(e);
            providerInfoCache.reset(keyName);
            return getFromCache();
        }
    } else {
        // открываем нормально
        return openByNameImpl(ctx, keyName);
    }
}

// Нормальное открытие крипто-контейнера
CryptoContext CryptoContextProvider::openByNameImpl(const ContextPtr& ctx, const QString& keyName)
{
    QString pin;
    QString correctedKeyName = keyName;
    QString keyStore = opts.config ? opts.config->keyStore : "HDImage";
    Id certId;
    QString certName;
    QString fqcnName;
    bool removable = false;

    // пытаемся получить информацию о крипто-контейнере из хранилища
    auto kc = opts.keyContainerProvider->provide(ctx, correctedKeyName);
    if (kc.has_value()) {
        removable = kc->removable;
        if (removable) {
            correctedKeyName = kc->name;
            fqcnName = kc->name;
        } else {
            // TODO: Сохранить с временным именем, после открытия контекста можно удалить, чтобы не замусоривалась папка
            //       с криптоконтейнерами и не было случайных пересечений

            // получаем информацию о ключе из БД
            auto fullName = getContainerFullName(kc->group, kc->name.isEmpty() ? kc->id : kc->name);
            if (!opts.store->isContainerExists(fullName)) {
                // если ещё ключ не был сохранен в хранилище КриптоПРО - сохраняем
                opts.store->saveContainerFiles(fullName, kc->files);
            }
            correctedKeyName = fullName;
            fqcnName = getContainerPath(keyStore, correctedKeyName);
        }
        pin = kc->pin;
        certId = kc->id;
        certName = kc->name;
    } else if (opts.config) {
        // получаем информацию о ключе из настроек
        auto key = opts.config->findKeyByName(correctedKeyName);
        if (key) {
            correctedKeyName = key->name;
            if (!key->store.isEmpty())
                keyStore = key->store;
            pin = key->pin;
        }
        fqcnName = getContainerPath(keyStore, correctedKeyName);
    }

    // открываем крипто-контейнер
    auto cryptoCtx = openCryptoContext(
        pin, correctedKeyName, keyStore, removable, certId, certName, opts.removableKeyContainers);
    cryptoCtx.fqcnName = fqcnName;
    return cryptoCtx;
}

bool CryptoContextProvider::isCacheUsed() const { return opts.config ? opts.config->useContextCache : false; }

CryptoContext CryptoContextProvider::openEmpty()
{
    HCRYPTPROV hProv;
    if (!CryptAcquireContext(&hProv, nullptr, nullptr, DefaultProvType, CRYPT_VERIFYCONTEXT | CRYPT_SILENT))
        throw CPCSPException("<4f754ff4> Cannot acquire context");

    return {
        .hProv = wrap(hProv,
            [](auto h) {
                if (!CryptReleaseContext(h, 0))
                    throw CPCSPException("<35b087da>");
            }),
        .keySpec = AT_KEYEXCHANGE,
    };
}

void CryptoContextProvider::resetCachedContext(const QString& keyName) { providerInfoCache.resetAll(keyName); }

void CryptoContextProvider::removableKCListChanged(
    std::vector<RemovableKeyContainer> added, std::vector<RemovableKeyContainer> removed)
{
    // если используется кэш - сбрасываем закешированные открытые контексты при извлечении контейнеров
    if (!isCacheUsed())
        return;
    for (const auto& c : removed) {
        providerInfoCache.resetAll(c.name);
    }
}
}
}
}
