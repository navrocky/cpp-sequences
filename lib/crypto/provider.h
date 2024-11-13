#pragma once

#include "definitions.h"

#include <lib/audit/definitions.h>
#include <lib/core/config.h>
#include <lib/core/required_ptr.h>

namespace Crypto {

struct ProviderOpts {
    Core::ConfigNode config;
    KeyContainerProviderNNPtr keyContainerProvider;
};

/// Крипто-провайдер
class Provider {
public:
    virtual ~Provider() { }
    /// @brief Получение класса, отвечающего за вычисление хэш-суммы
    virtual DigestNNPtr getDigest() const = 0;

    /// @brief Получение класса, отвечающего за вычисление RAW подписи
    virtual SignerNNPtr getSigner() const = 0;

    /// @brief Получение класса, отвечающего за вычисление CMS подписи
    virtual CMSSignerNNPtr getCMSSigner() const = 0;

    /// @brief Получение класса, отвечающего за получение информации о сертификате
    virtual CertInfoFetcherNNPtr getCertInfoFetcher() const = 0;

    /// @brief Получение класса, отвечающего за работу с ключевыми контейнерами
    virtual KeyContainersNNPtr getKeyContainers() const = 0;

    /// @brief Получение класса, отвечающего за работу с извлекаемыми ключевыми контейнерами
    virtual RemovableKeyContainersNNPtr getRemovableKeyContainers() const = 0;

    // Запустить все внутренние процессы в провайдере
    virtual void start() = 0;
};

}
