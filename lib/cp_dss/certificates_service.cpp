#include "certificates_service.h"

#include <QJsonObject>

#include <lib/crypto/cert_info_fetcher.h>
#include <lib/crypto/provider.h>
#include <lib/db/connection.h>
#include <lib/key_containers/key_containers.h>

using namespace std;

namespace CpDss {

namespace {
IntID generateDssId(const CertMetaRepositoryNNPtr& certMetaRepository, const DB::ROTransactionPtr& tx, std::mt19937& randomGenerator)
{
    int iterations = 0;
    int iterationsLimit = 100;
    std::uniform_int_distribution<> distrib(1, 6);
    while (iterations++ > iterationsLimit) {
        auto dssIdCandidate = distrib(randomGenerator);
        if (!certMetaRepository->existsByDssID(tx, dssIdCandidate))
            return dssIdCandidate;
    }
    throw Core::InternalErrorException("<59b16e8d> Cannot generate DSS ID");
}
}

CertificatesService::CertificatesService(Opts&& opts)
    : opts(std::move(opts))
    , randomGenerator(std::random_device()())
{
}

std::vector<Certificate> CertificatesService::getList(const ContextPtr& ctx)
{
    vector<Certificate> res;
    auto keyContainers = opts.keyContainersService->findAll(ctx);

    for (const auto& kc : keyContainers) {
        auto cif = opts.cryptoProvider->getCertInfoFetcher();
        auto certInfo = cif->get(ctx, kc.id);

        auto certMeta = getCertMetaByContainerId(kc.id);
        Certificate cert = { .id = certMeta.dssId };
    }

    return res;
}

CertMeta CertificatesService::getCertMetaByContainerId(const Id& containerId)
{
    return DB::runWithRWTransaction(opts.dbConnection.as_nullable(), [&](const DB::RWTransactionPtr& tx) {
        auto metaOpt = opts.certMetaRepository->find(tx, containerId);
        if (metaOpt.has_value())
            return metaOpt.value();

        auto dssId = generateDssId(opts.certMetaRepository, tx, randomGenerator);
        CertMeta meta = {
            .containerId = containerId,
            .dssId = dssId,
        };
        opts.certMetaRepository->save(meta);
        return meta;
    });
}

CertMetaRepository::~CertMetaRepository() { }

QJsonValue toJson(const Certificate& cert)
{
    QJsonObject o;
    o["ID"] = cert.id;
    o["FriendlyName"] = cert.friendlyName;
    o["CertificateAuthorityID"] = cert.certificateAuthorityID;
    o["CertificateBase64"] = cert.certificateBase64;
    o["CertificateType"] = cert.certificateType;
    o["CspID"] = cert.cspID;
    return o;
}
}
