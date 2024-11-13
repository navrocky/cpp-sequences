#include "tools.h"

#include <vector>

#include <QDebug>
#include <QLoggingCategory>
#include <QTextCodec>

#include <cpcsp/CSP_WinDef.h>

#include <lib/core/finalize.h>

#include "config.h"
#include "key_containers_file_store.h"
#include "pin_blocker.h"
#include "removable_key_containers.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

namespace {
Q_LOGGING_CATEGORY(log, "Crypto::CryptoPro::Impl::Tools")
}

QString getLastErrorMsg()
{
    auto errorCode = GetLastError();
    LPVOID lpMsgBuf;
    FormatMessageA(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr,
        errorCode, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), (LPTSTR)&lpMsgBuf, 0, nullptr);
    finalize { LocalFree(lpMsgBuf); };

    QTextCodec* codec = QTextCodec::codecForName("CP1251");
    return codec->toUnicode((const char*)lpMsgBuf).trimmed();
}

DWORD detectKeySpec(HCRYPTPROV prov)
{
    HCRYPTKEY hKey;
    if (CryptGetUserKey(prov, AT_KEYEXCHANGE, &hKey)) {
        finalize { CryptDestroyKey(hKey); };
        return AT_KEYEXCHANGE;
    }
    return AT_SIGNATURE;
}

CPCSPException::CPCSPException(const QString& type, const QString& msg)
    : Core::Exception(type, QString("%1: %2 (%3)").arg(msg, getLastErrorMsg()).arg(GetLastError()))
{
}

CPCSPException::CPCSPException(const QString& msg)
    : CPCSPException(Core::StdError::InternalError, msg)
{
}

QString getContainerPath(const QString& keyStore, const QString& certAlias)
{
    return QString("\\\\.\\%1\\%2").arg(keyStore, certAlias);
}

PCCERT_CONTEXT findCertBySerial(HCERTSTORE store, const QByteArray& serial)
{
    auto reversedSerial = serial;
    std::reverse(reversedSerial.begin(), reversedSerial.end());
    PCCERT_CONTEXT ctx = nullptr;
    while ((ctx = CertEnumCertificatesInStore(store, ctx))) {
        auto sn = ctx->pCertInfo->SerialNumber;
        if (sn.cbData == (DWORD)reversedSerial.size()
            && memcmp(sn.pbData, reversedSerial.data(), reversedSerial.size()) == 0) {
            return ctx;
        }
    }
    return nullptr;
}

Wrapper<PCCERT_CONTEXT> loadCertFromStore(const ConfigPtr& config, const QString& certAlias)
{
    if (!config->certStore)
        return Wrapper<PCCERT_CONTEXT>();
    auto certStoreConfig = config->certStore;

    auto certConfig = certStoreConfig->findCertByName(certAlias);
    if (!certConfig)
        return Wrapper<PCCERT_CONTEXT>();

    DWORD flags = CERT_STORE_OPEN_EXISTING_FLAG | CERT_STORE_READONLY_FLAG;
    switch (certStoreConfig->type) {
        case CertStoreType::System:
            flags |= CERT_SYSTEM_STORE_LOCAL_MACHINE;
            break;
        case CertStoreType::User:
            flags |= CERT_SYSTEM_STORE_CURRENT_USER;
            break;
    }

    std::vector<wchar_t> certStoreName(certStoreConfig->name.size() + 1);
    certStoreName[certStoreConfig->name.size()] = 0;
    certStoreConfig->name.toWCharArray(certStoreName.data());

    auto hCertStore = CertOpenStore(CERT_STORE_PROV_SYSTEM, 0, 0, flags, certStoreName.data());
    if (hCertStore == 0)
        throw CPCSPException("<24e56278> Cannot open cert store");
    auto certStore = wrap(hCertStore, [](auto h) {
        if (!CertCloseStore(h, 0))
            throw CPCSPException("<0f6cb170>");
    });

    auto certCtx = findCertBySerial(hCertStore, certConfig->serial);
    if (!certCtx)
        throw Core::NotFoundException(QString("<d102f4a5> Not found cert by serial with name: %1").arg(certAlias));
    return wrap(certCtx, [certStore](PCCERT_CONTEXT ctx) {
        if (!CertFreeCertificateContext(ctx))
            throw CPCSPException("<e5142f7b>");
    });
}

Wrapper<PCCERT_CONTEXT> getCertCtxFromProv(const ContextPtr& ctx, HCRYPTPROV hProv, DWORD keySpec)
{
    HCRYPTKEY hKey;
    if (!CryptGetUserKey(hProv, keySpec, &hKey))
        throw CPCSPException("<93d2f709>");
    finalize { CryptDestroyKey(hKey); };

    DWORD certSize;

    if (!CryptGetKeyParam(hKey, KP_CERTIFICATE, nullptr, &certSize, 0))
        throw CPCSPException("<08a68c9c>");

    std::vector<BYTE> body(certSize, 0);

    if (!CryptGetKeyParam(hKey, KP_CERTIFICATE, body.data(), &certSize, 0))
        throw CPCSPException("<91e001a9>");

    auto certCtx = CertCreateCertificateContext(Encoding, body.data(), body.size());
    if (!certCtx)
        throw CPCSPException("<20bb7552> Cannot create cert context");

    return wrap(certCtx, [](PCCERT_CONTEXT ctx) {
        if (!CertFreeCertificateContext(ctx))
            throw CPCSPException("<432e9082>");
    });
}

DWORD keyTypeToSpec(const QString& certAlias, const QString& type)
{
    if (type.isEmpty()) {
        return AT_KEYEXCHANGE;
    } else if (type == "exchange") {
        return AT_KEYEXCHANGE;
    } else if (type == "signature") {
        return AT_SIGNATURE;
    } else {
        throw Core::InternalErrorException(
            QString("<91cb937a> Unknown key type=%1 for alias=%2. Valid types: exchange, signature")
                .arg(type, certAlias));
    }
}

Q_GLOBAL_STATIC(PinBlocker, pinChecker)

Wrapper<ProviderInfo> createProvider(QString pin, QString keyName, QString keyStore, bool removable, Id certId,
    const QString& certName, const RemovableKeyContainersPtr& removableKeyContainers)
{
    ProviderInfo provInfo;

    std::u32string name;
    if (removable) {
        QString originalName;
        if (removableKeyContainers) {
            auto rkc = std::static_pointer_cast<Impl::RemovableKeyContainers>(removableKeyContainers);
            originalName = rkc->findOriginalNameByNormalized(keyName);
        }
        name = (originalName.isEmpty() ? keyName : originalName).toStdU32String();
    } else {
        name = getContainerPath(keyStore, keyName).toStdU32String();
    }

    static_assert(sizeof(name.c_str()[0]) == sizeof(wchar_t), "<0606bf17> wchar_t must be 4 byte size");

    if (!CryptAcquireContextW(
            &provInfo.hProv, (const wchar_t*)(name.c_str()), nullptr, DefaultProvType, CRYPT_SILENT)) {
        QString type = Core::StdError::InternalError;
        switch (GetLastError()) {
            case 2148073494:
                type = Core::StdError::NotFound;
                break;
        }
        throw CPCSPException(type, QString("<84a00695> Cannot acquire context: keyName=%1").arg(keyName));
    }

    DWORD pinInfoSize;
    CRYPT_PIN_INFO pinInfo;
    if (!CryptGetProvParam(provInfo.hProv, PP_PIN_INFO, 0, &pinInfoSize, 0))
        throw CPCSPException(Core::StdError::InternalError, QString("<aed026f0>"));
    if (pinInfoSize != sizeof(pinInfo))
        throw Core::InternalErrorException("<d8b2cd0c>");
    if (!CryptGetProvParam(provInfo.hProv, PP_PIN_INFO, (BYTE*)&pinInfo, &pinInfoSize, 0))
        throw CPCSPException(Core::StdError::InternalError, QString("<f7801367>"));

    switch (pinInfo.type) {
        case CRYPT_PIN_CLEAR:
            break;
        case CRYPT_PIN_PASSWD:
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

    provInfo.keySpec = detectKeySpec(provInfo.hProv);
    provInfo.certId = certId;
    provInfo.certName = certName;

    auto wrapped = wrap(provInfo, [](const auto& h) {
        if (!CryptReleaseContext(h.hProv, 0))
            throw CPCSPException("<d7a5e05c>");
    });

    if (!pin.isEmpty()) {
        // Если при открытии контейнера получаем ошибку pin кода, то сайнер приостанавливает дальнейшую работу
        // с этим ключом до дальнейшего перезапуска. Эта блокировка необходима для того, чтобы не блокировались
        // аппатные ключи из-за исчерпания попыток ввода некорректного пин кода.
        if (pinChecker->isBlocked(keyName, pin)) {
            throw Core::InternalErrorException(QString("<76ee9d8e> Pin blocked for container \"%1\". "
                                                       "Please check your configuration and restart Signer.")
                                                   .arg(keyName));
        }

        auto pinData = pin.toUtf8();
        if (!CryptSetProvParam(provInfo.hProv, PP_SIGNATURE_PIN, (const BYTE*)pinData.data(), 0)) {
            pinChecker->block(keyName, pin);
            throw CPCSPException(QString("<dd21c537> Cannot set pin: keyName=%1").arg(keyName));
        }
    }

    return wrapped;
}

CryptoContextProvider::CryptoContextProvider(const Opts& opts)
    : opts(opts)
    , providerInfoCache(100)
{
    if (opts.removableKeyContainers) {
        connect(opts.removableKeyContainers.get(), &RemovableKeyContainers::listChanged, this,
            &CryptoContextProvider::removableKClistChanged);
    }
}

CryptoContextProvider::ProviderInfoWrapper CryptoContextProvider::createByName(
    const ContextPtr& ctx, const QString& certAlias)
{
    if (isUseCache()) {
        auto getFromCache = [&] {
            return providerInfoCache.get(certAlias, [this, ctx](auto alias) { return createByNameImpl(ctx, alias); });
        };
        try {
            return getFromCache();
        } catch (const std::exception& e) {
            // в закешированном контексте могут быть ошибки, например, ключ вынули вставили. Поэтому сбрасываем кэш и
            // пробуем ещё раз
            qCWarning(log) << "<61a2ac90> Cached context open error. Reset cache and try again. Error is:" << e.what();
            providerInfoCache.reset(certAlias);
            return getFromCache();
        }
    } else {
        return createByNameImpl(ctx, certAlias);
    }
}

CryptoContextProvider::ProviderInfoWrapper CryptoContextProvider::createByNameImpl(
    const ContextPtr& ctx, const QString& certAlias)
{
    QString pin;
    QString keyName = certAlias;
    QString keyStore = opts.config ? opts.config->keyStore : "HDImage";
    Id certId;
    QString certName;

    auto kc = opts.keyContainerProvider->provide(ctx, certAlias);
    if (kc.has_value()) {
        if (kc->removable) {
            keyName = kc->name;
        } else {
            // TODO: Сохранить с временным именем, после открытия контекста можно удалить, чтобы не замусоривалась папка
            // с
            //       криптоконтейнерами и не было случайных пересечений
            // получаем информацию о ключе из БД
            auto fullName = getContainerFullName(kc->group, kc->name.isEmpty() ? kc->id : kc->name);
            if (!opts.store->isContainerExists(fullName)) {
                // если ещё ключ не был сохранен в хранилище КриптоПРО - сохраняем
                opts.store->saveContainerFiles(fullName, kc->files);
            }
            keyName = fullName;
        }
        pin = kc->pin;
        certId = kc->id;
        certName = kc->name;
    } else if (opts.config) {
        // получаем информацию о ключе из настроек
        auto key = opts.config->findKeyByName(certAlias);
        if (key) {
            keyName = key->name;
            if (!key->store.isEmpty())
                keyStore = key->store;
            pin = key->pin;
        }
    }

    return createProvider(pin, keyName, keyStore, kc->removable, certId, certName, opts.removableKeyContainers);
}

bool CryptoContextProvider::isUseCache() { return opts.config ? opts.config->useContextCache : false; }

CryptoContextProvider::ProviderInfoWrapper CryptoContextProvider::createEmpty()
{
    ProviderInfo provInfo;
    provInfo.keySpec = AT_KEYEXCHANGE;
    if (!CryptAcquireContext(&provInfo.hProv, nullptr, nullptr, DefaultProvType, CRYPT_VERIFYCONTEXT | CRYPT_SILENT))
        throw CPCSPException("<4f754ff4> Cannot acquire context");

    return wrap(provInfo, [](auto h) {
        if (!CryptReleaseContext(h.hProv, 0))
            throw CPCSPException("<35b087da>");
    });
}

void CryptoContextProvider::resetCachedContext(const QString& certAlias) { providerInfoCache.resetAll(certAlias); }

void CryptoContextProvider::removableKClistChanged(
    std::vector<RemovableKeyContainer> added, std::vector<RemovableKeyContainer> removed)
{
    if (!isUseCache())
        return;
    for (const auto& c : removed) {
        providerInfoCache.resetAll(c.name);
    }
}

QString getContainerFullName(const QString& group, const QString& name)
{
    return group.isEmpty() ? name : QString("%1/%2").arg(group, name);
}

Data getCryptFuncResultData(const std::function<bool(BYTE*, DWORD*)>& func, const QString& errorMessage)
{
    DWORD dataLen = 0;
    if (!func(nullptr, &dataLen))
        throw CPCSPException(errorMessage);
    Data res(dataLen, 0);

    static_assert(sizeof(BYTE) == sizeof(char));

    if (!func((BYTE*)res.data(), &dataLen))
        throw CPCSPException(errorMessage);
    return res;
}
}
}
}
