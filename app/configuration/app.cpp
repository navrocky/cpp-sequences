#include "app.h"

#include <QLoggingCategory>

#include <controllers/api_v1_controller.h>
#include <controllers/api_v2_controller.h>
#include <controllers/api_v3/audit_controller.h>
#include <controllers/api_v3/crypto_controller.h>
#include <controllers/api_v3/key_containers_controller.h>
#include <controllers/healthcheck_controller.h>
#include <controllers/main_page_controller.h>
#include <controllers/static_controller.h>
#include <controllers/swagger_controller.h>
#include <http/request_handler.h>
#include <lib/app/common/crypto_key_container_adapter.h>
#include <lib/app/services/key_container_metrics_service.h>
#include <lib/app/services/sign_metrics_service.h>
#include <lib/audit/api_log_backend.h>
#include <lib/audit/logger_log_backend.h>
#include <lib/auth/config_roles_repository.h>
#include <lib/auth/config_users_repository.h>
#include <lib/auth/permissions_service.h>
#include <lib/core/id_generator.h>
#include <lib/core/requests_watch_dog.h>
#include <lib/core/std_tools.h>
#include <lib/crypto/key_containers.h>
#include <lib/crypto/provider_factory.h>
#include <lib/db/sql/connection.h>
#include <lib/key_containers/key_containers.h>
#include <lib/key_containers/sql/key_container_files_repository.h>
#include <lib/key_containers/sql/key_containers_repository.h>
#include <lib/key_containers/sql/users_info_repository.h>
#include <lib/openid/client.h>
#include <lib/openid/configuration_service.h>
#include <lib/openid/jwt_token_validator.h>
#include <lib/telemetry/core/metrics/provider.h>
#include <lib/xml/smev3_signer.h>
#ifdef USE_CRYPTOPRO_DSS
#include <controllers/cp_dss/certs_controller.h>
#include <controllers/cp_dss/documents_controller.h>
#include <controllers/cp_dss/keys_controller.h>
#include <controllers/cp_dss/policy_controller.h>
#include <lib/cp_dss/certificates_service.h>
#include <lib/cp_dss/documents_service.h>
#include <lib/cp_dss/keys_service.h>
#include <lib/cp_dss/policy_service.h>
#endif
#ifdef USE_OPENSSL
#include <lib/crypto/openssl/provider.h>
#endif
#ifdef USE_CRYPTOPRO
#include <lib/crypto/cryptopro/provider.h>
#endif
#ifdef USE_DEBUG_TOOLS
#include <controllers/debug_controller.h>
#endif
#ifdef USE_NOTARIUS
#include <controllers/notarius_controller.h>
#include <lib/notarius/service.h>
#endif

#ifdef USE_SQL_STORAGE
#include <lib/audit/sql_log_backend.h>
#endif

#include "../middlewares/audit_middleware.h"
#include "../middlewares/basic_auth_middleware.h"
#include "../middlewares/check_protected_middleware.h"
#include "../middlewares/client_info_middleware.h"
#include "../middlewares/oauth2_middleware.h"
#include "storages.h"
#include "two_factor.h"

using namespace std;

namespace Configuration {

namespace {
Q_LOGGING_CATEGORY(log, "App")
}

App::App(const QVariant& rawConfig, const Config::ConfigNode& config, Configuration::Logger& loggerConfiguration)
    : shutdownForReload(false)
{
    loggerConfiguration.applyConfig(config);

    bool exitAfterStart = config["exitAfterStart"].getOrDefault(false);

    telemetryConf = make_shared<Configuration::Telemetry>();

    auto networkAccessManager = makeNNShared<QNetworkAccessManager>();

    Storages storages(config);

    Crypto::ProviderFactory providers;

#ifdef USE_OPENSSL
    qCDebug(log) << "<8ed8f220> Init OpenSSL";
    providers.reg(Crypto::OpenSSL::Provider::name(),
        [](const auto& opts) { return makeNNShared<Crypto::OpenSSL::Provider>(opts); });
#endif

#ifdef USE_CRYPTOPRO
    qCDebug(log) << "<aa888be7> Init CryptoPro CSP";
    providers.reg(Crypto::CryptoPro::Provider::name(), [&](const auto& opts) {
        return makeNNShared<Crypto::CryptoPro::Provider>(opts,
            Crypto::CryptoPro::Provider::Opts {
                .metricsProvider = telemetryConf->getProvider(),
            });
    });
#endif

    auto idGenerator = makeNNShared<Core::UuidIdGenerator>();

    const auto& auditConfig = config["audit"];
    std::vector<Audit::LogBackendPtr> auditLogBackends;
    auto auditLoggerConfig = auditConfig["logger"];
    if (auditLoggerConfig["enabled"].getOrDefault(false)) {
        auditLogBackends.push_back(std::make_shared<Audit::LoggerLogBackend>());
    }
#ifdef USE_SQL_STORAGE
    auto auditSqlConfig = auditConfig["sql"];
    if (auditSqlConfig["enabled"].getOrDefault(false)) {
        auto dbConnection = makeNNShared<DB::Sql::Connection>(DB::Sql::Connection::Opts {
            .driver = auditSqlConfig["driver"].getOrDefault<QString>("QPSQL").toUpper(),
            .hostName = auditSqlConfig["host"].getOrDefault<QString>(""),
            .port = auditSqlConfig["port"].getOrDefault<int>(0),
            .databaseName = auditSqlConfig["database"].getOrDefault<QString>(""),
            .userName = auditSqlConfig["user"].getOrDefault<QString>(""),
            .password = auditSqlConfig["password"].getOrDefault<QString>(""),
        });

        auditLogBackends.push_back(std::make_shared<Audit::SqlLogBackend>(Audit::SqlLogBackend::Opts {
            .dbConnection = dbConnection,
            .tableName = auditSqlConfig["table"].getRequired<QString>(),
        }));
    }

#endif

    auto auditApiConfig = auditConfig["api"];
    if (auditApiConfig["enabled"].getOrDefault(false)) {
        auditLogBackends.push_back(std::make_shared<Audit::ApiLogBackend>(Audit::ApiLogBackend::Opts {
            .baseUrl = auditApiConfig["baseUrl"].getRequired<QString>(),
            .basicAuthLogin = auditApiConfig["basicAuthLogin"].getOrDefault<QString>(),
            .basicAuthPassword = auditApiConfig["basicAuthPassword"].getOrDefault<QString>(),
            .logRequests = auditApiConfig["logRequests"].getOrDefault(false),
            .logResponses = auditApiConfig["logResponses"].getOrDefault(false),
        }));
    }

    auto auditLog = makeNNShared<Audit::Log>(Audit::Log::Opts {
        .idGenerator = idGenerator,
        .backends = auditLogBackends,
    });

    TwoFactor twoFactor(TwoFactor::Opts {
        .networkAccessManager = networkAccessManager,
        .auditLog = auditLog,
        .config = config,
        .dbConnection = storages.getDbConnection(),
        .konturUserMappingRepository = storages.getKonturUserMappingRepository(),
    });

    auto cryptoKeyContainerAdapter
        = makeNNShared<::App::Common::CryptoKeyContainerAdapter>(::App::Common::CryptoKeyContainerAdapter::Opts {
            .dbConnection = storages.getDbConnection(),
            .kcFilesRepo = storages.getKeyContainerFilesRepo(),
            .auditLog = auditLog,
        });

    auto providerName = config["provider"].getRequired<QString>();

    Crypto::ProviderOpts providerOpts = {
        .config = config[providerName],
        .keyContainerProvider = cryptoKeyContainerAdapter,
    };

    auto provider = providers.build(providerName, providerOpts);
    qCInfo(log) << "<697f3598> Use crypto provider:" << providerName;

    auto smev3XmlSigner = makeNNShared<XML::Smev3Signer>(provider);
    auto watchDogConfig = config["watchDog"];
    bool terminateOnHung = watchDogConfig["terminateOnHung"].getOrDefault(true);
    auto requestsWatchDog = makeNNShared<Core::RequestsWatchDog>(Core::RequestsWatchDog::Opts {
        .checkIntervalInMsecs = watchDogConfig["checkIntervalInMsecs"].getOrDefault(1000),
        .timeLimitInMsecs = watchDogConfig["timeLimitInMsecs"].getOrDefault(20000),
        .onHung =
            [terminateOnHung](const auto& info) {
                if (terminateOnHung) {
                    qCCritical(log) << "<bd05dc1f> Terminating on hung requests";
                    _exit(1);
                }
            },
    });

    auto rolesRepository = makeNNShared<Auth::ConfigRolesRepository>(config);
    auto usersRepository = make_shared<Auth::ConfigUsersRepository>(Auth::ConfigUsersRepository::Opts {
        .configNode = config,
        .rolesRepository = rolesRepository,
    });
    auto permissionService = makeNNShared<Auth::PermissionsService>(Auth::PermissionsService::Opts {
        .rolesRepository = rolesRepository,
    });

    auto openIdConfig = config["openId"];
    auto openIdEnabled = openIdConfig["enabled"].getOrDefault(false);
    QString openIdClientId;
    OpenId::ConfigurationServicePtr openIdConfService;
    OpenId::JwtTokenValidatorPtr jwtValidator;

    if (openIdEnabled) {
        openIdClientId = openIdConfig["clientId"].getRequired<QString>();
        auto openIdClient = makeNNShared<OpenId::HttpClient>(OpenId::HttpClient::Opts {
            .networkAccessManager = networkAccessManager,
        });
        auto confService = makeNNShared<OpenId::ConfigurationServiceImpl>(OpenId::ConfigurationServiceImpl::Opts {
            .configurationUrl = openIdConfig["configurationUrl"].getRequired<QString>(),
            .client = openIdClient,
        });
        openIdConfService = confService.as_nullable();
        jwtValidator = makeNNShared<OpenId::JwtTokenValidator>(OpenId::JwtTokenValidator::Opts {
                                                                   .configurationService = confService,
                                                                   .cryptoProvider = provider,
                                                               })
                           .as_nullable();
    }

    auto logRequestsConfig = config["logRequests"];
    auto logResponsesConfig = config["logResponses"];

    auto requestHandler = std::make_shared<HTTP::RequestHandler>(HTTP::RequestHandler::Opts {
        .basePath = config["basePath"].getOrDefault(QString()),
        .maxRequestsInFlight = config["maxRequestsInFlight"].getOrDefault(100),
        .logRequests = logRequestsConfig["enabled"].getOrDefault(true),
        .logRequestsMaxSize = logRequestsConfig["maxSize"].getOrDefault(2000),
        .logResponses = logResponsesConfig["enabled"].getOrDefault(false),
        .logResponsesMaxSize = logResponsesConfig["maxSize"].getOrDefault(2000),
        .watchDog = requestsWatchDog,
        .metricsProvider = telemetryConf->getProvider(),
    });
    requestHandler->addMiddleware(makeNNShared<BasicAuthMiddleware>(usersRepository));
    if (jwtValidator) {
        requestHandler->addMiddleware(makeNNShared<OAuth2Middleware>(OAuth2Middleware::Opts {
            .jwtValidator = cpp::check_not_null(jwtValidator),
            .clientId = openIdClientId,
        }));
    }
    requestHandler->addMiddleware(makeNNShared<CheckProtectedMiddleware>());
    requestHandler->addMiddleware(makeNNShared<AuditMiddleware>(AuditMiddleware::Opts {
        .permissionsService = permissionService,
    }));
    requestHandler->addMiddleware(makeNNShared<ClientInfoMiddleware>());

    auto keyContainersService
        = makeNNShared<KeyContainers::KeyContainersService>(KeyContainers::KeyContainersService::Opts {
            .dbConnection = storages.getDbConnection(),
            .idGenerator = idGenerator,
            .repository = storages.getKeyContainersRepo(),
            .filesRepository = storages.getKeyContainerFilesRepo(),
            .usersInfoRepository = storages.getUsersInfoRepo(),
            .permissionsService = permissionService,
            .containerFilesValidator = cryptoKeyContainerAdapter,
        });

    cryptoKeyContainerAdapter->setCryptoProvider(provider.as_nullable());
    cryptoKeyContainerAdapter->setKcService(keyContainersService.as_nullable());

    makeNNShared<::App::Services::KeyContainerMetricsService>(::App::Services::KeyContainerMetricsService::Opts {
        .metricsProvider = telemetryConf->getProvider(),
        .keyContainersService = keyContainersService,
        .cryptoProvider = provider,
        .checkIntervalInMsecs = config["checkCertificatesIntervalMsec"].getOrDefault(60 * 1000),
    });

    auto signMetricsService
        = makeNNShared<::App::Services::SignMetricsServiceImpl>(::App::Services::SignMetricsServiceImpl::Opts {
            .metricsProvider = telemetryConf->getProvider(),
        });

#ifdef USE_CRYPTOPRO_DSS
    auto dssCertificatesService = makeNNShared<CpDss::CertificatesService>(CpDss::CertificatesService::Opts {
        .keyContainersService = keyContainersService,
        .usersInfoRepo = storages.getUsersInfoRepo(),
        .cryptoProvider = provider,
        .certMetaRepo = storages.getDssCertMetaRepo(),
        .dbConnection = storages.getDbConnection(),
    });

    auto dssDocumentsService = makeNNShared<CpDss::DocumentsService>(CpDss::DocumentsService::Opts {
        .cryptoProvider = provider,
        .certMetaRepo = storages.getDssCertMetaRepo(),
        .dbConnection = storages.getDbConnection(),
        .twoFactorService = twoFactor.service,
        .keyContainersService = keyContainersService,
        .signMetricsService = signMetricsService,
    });

    auto dssPolicyService = makeNNShared<CpDss::PolicyService>(CpDss::PolicyService::Opts {});
    auto dssKeysService = makeNNShared<CpDss::KeysService>(CpDss::KeysService::Opts {
        .cryptoProvider = provider,
        .certMetaRepo = storages.getDssCertMetaRepo(),
        .dbConnection = storages.getDbConnection(),
        .keyContainersService = keyContainersService,
        .auditLog = auditLog,
    });
#endif

    controllers.push_back(make_shared<HealthcheckController>(requestHandler));
    controllers.push_back(make_shared<MainPageController>(requestHandler));
    controllers.push_back(make_shared<ApiV1Controller>(requestHandler,
        ApiV1Controller::Opts {
            .provider = provider,
            .xmlSigner = smev3XmlSigner,
            .auditLog = auditLog,
            .twoFactorService = twoFactor.service,
            .keyContainersService = keyContainersService,
            .signMetricsService = signMetricsService,
            .metricsProvider = telemetryConf->getProvider(),
        }));
    controllers.push_back(make_shared<ApiV2Controller>(requestHandler,
        ApiV2Controller::Opts {
            .provider = provider,
            .xmlSigner = smev3XmlSigner,
            .auditLog = auditLog,
            .twoFactorService = twoFactor.service,
            .keyContainersService = keyContainersService,
            .signMetricsService = signMetricsService,
            .metricsProvider = telemetryConf->getProvider(),
        }));
    controllers.push_back(make_shared<ApiV3::CryptoController>(requestHandler,
        ApiV3::CryptoController::Opts {
            .provider = provider,
            .xmlSigner = smev3XmlSigner,
            .auditLog = auditLog,
            .twoFactorService = twoFactor.service,
            .keyContainersService = keyContainersService,
            .signMetricsService = signMetricsService,
            .metricsProvider = telemetryConf->getProvider(),
        }));
    controllers.push_back(make_shared<ApiV3::KeyContainersController>(requestHandler,
        ApiV3::KeyContainersController::Opts {
            .keyContainersService = keyContainersService,
            .cryptoProvider = provider,
            .auditLog = auditLog,
            .metricsProvider = telemetryConf->getProvider(),
        }));
    controllers.push_back(make_shared<ApiV3::AuditController>(requestHandler));
#ifdef USE_CRYPTOPRO_DSS
    controllers.push_back(make_shared<CpDss::CertsController>(requestHandler,
        CpDss::CertsController::Opts {
            .certificatesService = dssCertificatesService,
            .auditLog = auditLog,
        }));
    controllers.push_back(make_shared<CpDss::DocumentsController>(requestHandler,
        CpDss::DocumentsController::Opts {
            .documentsService = dssDocumentsService,
            .auditLog = auditLog,
        }));
    controllers.push_back(make_shared<CpDss::PolicyController>(requestHandler,
        CpDss::PolicyController::Opts {
            .policyService = dssPolicyService,
            .sslEnabled = httpServer ? httpServer->isSslEnabled() : false,
        }));
    controllers.push_back(make_shared<CpDss::KeysController>(requestHandler,
        CpDss::KeysController::Opts {
            .keysService = dssKeysService,
        }));
#endif
#ifdef USE_NOTARIUS
    auto notariusConfig = config["notarius"];
    auto notariusEnabled = notariusConfig["enabled"].getOrDefault(false);
    if (notariusEnabled) {
        auto notariusService = makeNNShared<Notarius::Service>(Notarius::Service::Opts {
            .cryptoProvider = provider,
            .auditLog = auditLog,
            .twoFactorService = twoFactor.service,
            .keyContainersService = keyContainersService,
            .signMetricsService = signMetricsService,
            .infoExpiresInSec = notariusConfig["infoExpiresInSec"].getOrDefault(5 * 60),
            .healthCheckExpiresInSec = notariusConfig["healthCheckExpiresInSec"].getOrDefault(1 * 60),
            .instanceId = notariusConfig["instanceId"].getRequired<QString>(),
            .configuration = rawConfig,
            .gitCommit = notariusConfig["gitCommit"].getOrDefault<QString>(GIT_REVISION),
            .name = notariusConfig["name"].getOrDefault<QString>("signer-notarius"),
            .group = notariusConfig["group"].getOrDefault<QString>("pro.rnds"),
            .version = notariusConfig["version"].getOrDefault<QString>(APP_VERSION),
            .infoHashAlgorithm = Crypto::Digest::stringToAlgorithm(
                notariusConfig["infoHashAlgorithm"].getOrDefault<QString>("GOST_3411_2012_256")),

        });
        controllers.push_back(make_shared<NotariusController>(NotariusController::Opts {
            .requestHandler = cpp::assume_not_null(requestHandler),
            .notariusService = notariusService,
        }));
    }
#endif

#ifdef USE_DEBUG_TOOLS
    controllers.push_back(make_shared<DebugController>(requestHandler));
#endif
    telemetryConf->configureRequestHandler(requestHandler);

    if (!exitAfterStart) {
        systemSignalHandler = make_shared<SystemSignalHandler>(SystemSignalHandler::Term | SystemSignalHandler::Int);

        httpServer = make_shared<HTTP::Server>(config, requestHandler);

        qCInfo(log) << "<a2518af6> Signer listening on port:" << httpServer->getPort();

        gracefulShutdown = make_shared<GracefulShutdown>(
            httpServer->getServer(), requestHandler, config["shutdownTimeout"].getOrDefault(10000));

        QObject::connect(systemSignalHandler.get(), &SystemSignalHandler::onSignal, gracefulShutdown.get(), [&]() {
            shutdownForReload = false;
            gracefulShutdown->shutdown();
        });

        QObject::connect(gracefulShutdown.get(), &GracefulShutdown::onClose, this, [this]() {
            if (shutdownForReload) {
                emit shutdowned();
            } else {
                qCDebug(log) << "<26bc7616> Close application";
                QCoreApplication::exit();
            }
        });

        QObject::connect(gracefulShutdown.get(), &GracefulShutdown::onCloseByTimeout, this, [this]() {
            if (shutdownForReload) {
                emit shutdowned();
            } else {
                qCWarning(log) << "<d0f22e85> Timeout reached. Terminating";
                _exit(1);
            }
        });

        // start crypto provider
        provider->start();
    }

    // static controllers must be latest in initialization sequence
    controllers.push_back(make_shared<SwaggerController>(requestHandler,
        SwaggerController::Opts {
            .sslEnabled = httpServer->isSslEnabled(),
            .clientId = openIdClientId,
            .openIdConfService = openIdConfService,
            .appName = config["appName"].getOrDefault(QString("Signer")),
            .productInfoUrl = config["productInfoUrl"].getOrDefault(QString("https://rnds.pro")),
            .hideApiV1 = config["hideApiV1"].getOrDefault(false),
            .hideApiV2 = config["hideApiV2"].getOrDefault(false),
            .hideApiV3 = config["hideApiV3"].getOrDefault(false),
#ifdef USE_CRYPTOPRO_DSS
            .hideApiDss = config["hideApiDss"].getOrDefault(false),
#else
            .hideApiDss = true,
#endif
#ifdef USE_NOTARIUS
            .hideApiNotarius = !notariusEnabled || config["hideApiNotarius"].getOrDefault(false),
#else
            .hideApiNotarius = true,
#endif
            .hideApiOther = config["hideApiOther"].getOrDefault(false),
        }));
    controllers.push_back(make_shared<StaticController>(requestHandler));

    // logging all registered metrics
    if (log().isDebugEnabled()) {
        auto metrics = telemetryConf->getProvider()->getMetricsInfo();
        std::sort(metrics.begin(), metrics.end(), [](const auto& a, const auto& b) { return a.name < b.name; });
        auto metricsString = metrics >> mapToVector([](const auto& mi) {
            return QString("  %1 (%2): %3").arg(mi.name, mi.type, mi.description);
        }) >> joinToString("\n");

        qCDebug(log).noquote().nospace() << "<b7f52f80> Registered metrics:\n" << metricsString;
    }
}

void App::shutdown()
{
    shutdownForReload = true;
    if (gracefulShutdown)
        gracefulShutdown->shutdown();
}

}
