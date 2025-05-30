#pragma once

#include "definitions.h"

#include <lib/audit/definitions.h>
#include <lib/config/config_node.h>
#include <lib/core/required_ptr.h>

class QNetworkAccessManager;

namespace Crypto {

struct ProviderOpts {
    Config::ConfigNode config;
    KeyContainerProviderNNPtr keyContainerProvider;
};

/// Крипто-провайдер
class Provider {
public:
    virtual ~Provider() { }
    /// Получение класса, отвечающего за вычисление хэш-суммы
    virtual DigestNNPtr getDigest() const = 0;

    /// Получение класса, отвечающего за вычисление RAW подписи
    virtual SignerNNPtr getSigner() const = 0;

    /// Получение класса, отвечающего за вычисление CMS подписи
    virtual CMSSignerNNPtr getCMSSigner() const = 0;

    /// Получение класса, отвечающего за получение информации о сертификате
    virtual CertInfoFetcherNNPtr getCertInfoFetcher() const = 0;

    /// Получение класса, отвечающего за работу с ключевыми контейнерами
    virtual KeyContainersNNPtr getKeyContainers() const = 0;

    /// Получение класса, отвечающего за работу с извлекаемыми ключевыми контейнерами
    virtual RemovableKeyContainersNNPtr getRemovableKeyContainers() const = 0;

#ifdef USE_CRYPTOPRO_DSS
    /// Получение класса, предоставляющего функции эмуляции КриптоПро DSS
    virtual CpDssNNPtr getCpDss() const = 0;
#endif

    /// Запустить все внутренние процессы в провайдере
    virtual void start() = 0;
};

}
