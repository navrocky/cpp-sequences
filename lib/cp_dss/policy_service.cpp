#include "policy_service.h"

namespace CpDss {

PolicyService::PolicyService(Opts&& opts)
    : opts(std::move(opts))
{
}

Policy PolicyService::getPolicy(const ContextPtr& ctx, const QString& requestHost)
{
    return Policy {
        .actionPolicy = {
            Policy::ActionPolicy {
                .action = Policy::ActionPolicy::Action::SignDocument,
                .displayName = "Подпись документа",
                .uri= "http://dss.cryptopro.ru/identity/claims/action/SignDocument",
                .mfaRequired = false,
            },
        },
        .allowHashSigning = true,
        .allowThirdPartyTsp = false,
        .allowedSignatureTypes = {SignatureType::GOST3410},
        .caPolicy = {
            Policy::CaPolicy {
                .active = true,
                .allowUserMode = false,
                .caType = Policy::DSSCAType::CryptoProCA20Enroll,
                .cryptoProviderInfos = {
                    { "1.2.643.2.2.50.1.9.16527438.14395276.12208347.4971100.25941.39364", {
                        Policy::DssCryptoProviderInfo { .provType=80 },
                        Policy::DssCryptoProviderInfo { .provType=81 },
                    }},
                    { "1.2.643.2.2.50.1.9.4615413.6387539.11880314.400913.20334.35559", {
                        Policy::DssCryptoProviderInfo { .provType=80 },
                        Policy::DssCryptoProviderInfo { .provType=81 },
                    }},
                    { "1.2.643.2.2.50.1.9.5417228.11434258.10439832.13751491.60274.12452", {
                        Policy::DssCryptoProviderInfo { .provType=80 },
                        Policy::DssCryptoProviderInfo { .provType=81 },
                        Policy::DssCryptoProviderInfo { .provType=75 },
                    }},
                    { "1.2.643.2.2.50.1.9.5816862.5287780.9324084.1878924.21878.8666", {
                        Policy::DssCryptoProviderInfo { .provType=80 },
                        Policy::DssCryptoProviderInfo { .provType=81 },
                    }},
                },
                .ekuTemplates = {
                    { "Тестовый квалифицированный сертификат DSS", { "1.2.643.2.2.50.1.9.16527438.14395276.12208347.4971100.25941.39364" }},
                    { "Тестовый квалифицированный сертификат DSS (срок действия сертификата сутки)", { "1.2.643.2.2.50.1.9.5816862.5287780.9324084.1878924.21878.8666" }},
                    { "Тестовый квалифицированный сертификат DSS для email (срок действия сертификата сутки)", { "1.2.643.2.2.50.1.9.4615413.6387539.11880314.400913.20334.35559" }},
                    { "Тестовый сертификат - 7 дней, ЗК - 1 день", { "1.2.643.2.2.50.1.9.5417228.11434258.10439832.13751491.60274.12452" }},
                },
                .id = 7,
                .name = "Тестовый УЦ (ГОСТ 2012)",
                .namePolicy = {
                    SubjectNameComponent {
                        .isRequired = true,
                        .order = 0,
                        .oid = "2.5.4.3",
                        .name = "Общее имя",
                        .stringIdentifier = "CN",
                    },
                    SubjectNameComponent {
                        .isRequired = false,
                        .order = 1,
                        .oid = "2.5.4.4",
                        .name = "Фамилия",
                        .stringIdentifier = "SN",
                    },
                    SubjectNameComponent {
                        .isRequired = false,
                        .order = 2,
                        .oid = "2.5.4.42",
                        .name = "Имя и отчество",
                        .stringIdentifier = "G",
                    },
                    SubjectNameComponent {
                        .isRequired = false,
                        .order = 3,
                        .oid = "2.5.4.6",
                        .name = "Страна/регион",
                        .stringIdentifier = "C",
                    },
                    SubjectNameComponent {
                        .isRequired = false,
                        .order = 4,
                        .oid = "2.5.4.8",
                        .name = "Область",
                        .stringIdentifier = "S",
                    },
                    SubjectNameComponent {
                        .isRequired = false,
                        .order = 5,
                        .oid = "2.5.4.7",
                        .name = "Город",
                        .stringIdentifier = "L",
                    },
                    SubjectNameComponent {
                        .isRequired = false,
                        .order = 6,
                        .oid = "2.5.4.9",
                        .name = "Адрес",
                        .stringIdentifier = "STREET",
                    },
                    SubjectNameComponent {
                        .isRequired = false,
                        .order = 7,
                        .oid = "2.5.4.10",
                        .name = "Организация",
                        .stringIdentifier = "O",
                    },
                    SubjectNameComponent {
                        .isRequired = false,
                        .order = 8,
                        .oid = "2.5.4.11",
                        .name = "Подразделение",
                        .stringIdentifier = "OU",
                    },
                },
            },
        },
    };
}
}
