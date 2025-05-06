#include "provider.h"

#include <openssl/conf.h>
#include <openssl/engine.h>
#include <openssl/evp.h>
#include <openssl/opensslv.h>

#include <QDir>
#include <QFileInfo>
#include <QLoggingCategory>
#include <QRegularExpression>

#include <lib/core/exception.h>
#include <lib/core/finalize.h>

#include "impl/cert_info_fetcher.h"
#include "impl/cms_signer.h"
#include "impl/config.h"
#include "impl/digest.h"
#include "impl/key_containers.h"
#include "impl/removable_key_containers.h"
#include "impl/signer.h"
#include "impl/tools.h"
#include "impl/x509_cert_repository.h"

namespace Crypto {
namespace OpenSSL {

namespace {
Q_LOGGING_CATEGORY(log, "OpenSSL::Provider")

void finalizeProvider() { OPENSSL_cleanup(); }
}

Provider::Provider(const ProviderOpts& opts)
{
    auto cfg = std::make_shared<Impl::Config>(opts.config);
    init(cfg);

    auto certKeyRepo = std::make_shared<Impl::X509CertKeyProxyRepository>(std::vector<Impl::X509CertKeyRepositoryPtr> {
        std::make_shared<Impl::X509CertKeyContainersRepository>(opts.keyContainerProvider.as_nullable()),
        std::make_shared<Impl::X509CertKeyFileRepository>(cfg),
    });

    digest = std::make_shared<Impl::Digest>();
    signer = std::make_shared<Impl::Signer>(Impl::Signer::Opts { .certKeyRepo = certKeyRepo });
    cmsSigner = std::make_shared<Impl::CMSSigner>(Impl::CMSSigner::Opts { .certKeyRepo = certKeyRepo });
    certInfoFetcher
        = std::make_shared<Impl::CertInfoFetcher>(Impl::CertInfoFetcher::Opts { .certKeyRepo = certKeyRepo });
    keyContainers = std::make_shared<Impl::KeyContainers>();
    removableKeyContainers = std::make_shared<Impl::RemovableKeyContainers>();
}

Provider::~Provider() { }

void Provider::globalFinalize() { OPENSSL_cleanup(); }

DigestNNPtr Provider::getDigest() const { return cpp::check_not_null(digest); }

SignerNNPtr Provider::getSigner() const { return cpp::check_not_null(signer); }

CMSSignerNNPtr Provider::getCMSSigner() const { return cpp::check_not_null(cmsSigner); }

CertInfoFetcherNNPtr Provider::getCertInfoFetcher() const { return cpp::assume_not_null(certInfoFetcher); }

KeyContainersNNPtr Provider::getKeyContainers() const { return cpp::check_not_null(keyContainers); }

RemovableKeyContainersNNPtr Provider::getRemovableKeyContainers() const
{
    return cpp::check_not_null(removableKeyContainers);
}

#ifdef USE_CRYPTOPRO_DSS
CpDssNNPtr Provider::getCpDss() const { throw Core::TODOException("<b9a86b47>"); }
#endif

void Provider::start() { }

void Provider::init(const Impl::ConfigPtr& config)
{
    static bool initialized = false;
    if (initialized)
        return;
    initialized = true;

    qCDebug(log).noquote().nospace() << "<4eab4174> OpenSSL info: version=" << OpenSSL_version(OPENSSL_VERSION);

    Impl::check(OPENSSL_init_crypto(OPENSSL_INIT_ADD_ALL_DIGESTS | OPENSSL_INIT_LOAD_CONFIG
                        | OPENSSL_INIT_ADD_ALL_CIPHERS | OPENSSL_INIT_LOAD_CRYPTO_STRINGS,
                    nullptr),
        "<ccccab2d> OPENSSL_init_crypto");

    qCDebug(log) << "<56727a9b> Supported ciphers:" << Impl::validOpenSSLNames(OBJ_NAME_TYPE_CIPHER_METH);
    qCDebug(log) << "<6f5e0790> Supported digests:" << Impl::validOpenSSLNames(OBJ_NAME_TYPE_MD_METH);

    atexit(finalizeProvider);
}

}
}
