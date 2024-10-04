#include "certificates_service.h"

#include <QJsonObject>

#include <lib/core/std_tools.h>
#include <lib/crypto/asn1_parser.h>
#include <lib/crypto/cert_info_fetcher.h>
#include <lib/crypto/digest.h>
#include <lib/crypto/provider.h>
#include <lib/db/connection.h>
#include <lib/key_containers/key_containers.h>

using namespace std;
using namespace Core::Json;

namespace CpDss {

namespace {
IntID generateDssId(
    const DB::ROTransactionPtr& tx, const CertMetaRepositoryNNPtr& certMetaRepository, std::mt19937& randomGenerator)
{
    int iterations = 0;
    int iterationsLimit = 100;
    uniform_int_distribution<IntID> distrib(0, numeric_limits<IntID>::max());
    while (iterations++ < iterationsLimit) {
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

Q_GLOBAL_STATIC_WITH_ARGS(QRegularExpression, NAME_PART_KEY_VALUE_RX, ("^([^=]+)=(.+)$"))

QString getKnownName(const QString& key)
{
    if (key == "CN")
        return QString::fromUtf8("Общее имя");
    if (key == "O")
        return QString::fromUtf8("Организация");
    if (key == "OU")
        return QString::fromUtf8("Подразделение");
    if (key == "STREET")
        return QString::fromUtf8("Адрес");
    if (key == "L")
        return QString::fromUtf8("Город");
    if (key == "S")
        return QString::fromUtf8("Область");
    if (key == "C")
        return QString::fromUtf8("Страна");
    if (key == "E")
        return QString::fromUtf8("Адрес Е-Mail");
    return key;
}

Certificate::SubjectNameComponent parseSubjectNamePart(const QString& name)
{
    auto m = NAME_PART_KEY_VALUE_RX->match(name);
    if (!m.hasMatch())
        throw Core::InternalErrorException(QString("<93a0a369> Invalid part of name: %1").arg(name));
    auto key = m.captured(1).trimmed();
    auto value = m.captured(2).trimmed();
    return {
        .isRequired = false, // TODO
        .name = getKnownName(key),
        .value = value,
    };
}

std::vector<Certificate::SubjectNameComponent> parseSubjectName(const Crypto::X500Name& name)
{
    int i = 1;
    return name >> mapToVector([&](const Crypto::X500NamePart& p) {
        return Certificate::SubjectNameComponent {
            .isRequired = false,
            .order = i++,
            .oid = p.oid,
            .name = getKnownName(p.name),
            .stringIdentifier = p.name,
            .value = p.value,
        };
    });
}

std::vector<QString> getHashesForCert(const Crypto::CertInfoFetcher::Info& info)
{
    // TODO. Найти способ получить алгоритмы из сертификата
    if (info.signatureAlgOid == "1.2.643.7.1.1.3.2") {
        return { "GR 34.11-2012 256" };
    } else if (info.signatureAlgOid == "1.2.643.7.1.1.3.3") {
        return { "GR 34.11-2012 512" };
    } else {
        throw Core::InternalErrorException(
            QString("<d8cb5bf4> Cannot get hash algorithm for signature algorithm: %1").arg(info.signatureAlgOid));
    }
}

std::vector<Certificate> CertificatesService::getList(const ContextPtr& ctx)
{
    vector<Certificate> res;
    auto keyContainers = opts.keyContainersService->findAll(ctx);
    auto cif = opts.cryptoProvider->getCertInfoFetcher();
    auto dgst = opts.cryptoProvider->getDigest();

    map<Id, Crypto::CertInfoFetcher::Info> certInfos;
    for (const auto& kc : keyContainers) {
        certInfos[kc.id] = cif->get(ctx, kc.id);
    }

    DB::runWithRWTransaction(opts.dbConnection.as_nullable(), [&](const DB::RWTransactionPtr& tx) {
        for (const auto& kc : keyContainers) {
            auto certInfo = cif->get(ctx, kc.id);

            auto userInfo = opts.usersInfoRepo->findById(tx, kc.userInfoId);
            auto certMeta = getCertMetaByContainerId(tx, kc.id);

            auto thumbprint = dgst->calc(ctx, Crypto::Digest::Algorithm::SHA1, certInfo.body);

            Certificate cert = {
                .id = certMeta.dssId,
                .dName = certInfo.subject,
                .subjectName = parseSubjectName(certInfo.subjectName),
                .issuerName = parseSubjectName(certInfo.issuerName),
                .thumbprint = thumbprint.toHex().toUpper(),
                .validFrom = static_cast<int>(certInfo.notBefore.toSecsSinceEpoch()),
                .validTo = static_cast<int>(certInfo.notAfter.toSecsSinceEpoch()),
                .certificateBase64 = certInfo.body.toBase64(),
                .certificateAuthorityID = 7, // TODO
                .cspID = "3c4617c7-117b-4a34-b299-2a86bdace6c9", // TODO: ID инсталляции?
                .hashAlgorithms = getHashesForCert(certInfo),
                .privateKeyNotAfter = certInfo.notAfter, // TODO: Найти способ получить из приватного ключа
                .privateKeyNotBefore = certInfo.notBefore, // TODO: Найти способ получить из приватного ключа
                .hasPin = certInfo.hasPin,
                .friendlyName = kc.name,
                .certificateType = Certificate::Type::ServerSide,
                .storage = Certificate::KeyStorageType::Server,
                .storageInfo = { Certificate::ServerKeyStorageInfo {} },
                .remainingPinAttempts = 10, // TODO
                .serialNumber = certInfo.serial.toHex().toUpper(),
                .userId = kc.userInfoId,

            };
            res.push_back(cert);
        }
    });

    return res;
}

CertMeta CertificatesService::getCertMetaByContainerId(const DB::RWTransactionPtr& tx, const Id& containerId)
{
    auto metaOpt = opts.certMetaRepo->find(tx, containerId);
    if (metaOpt.has_value())
        return metaOpt.value();

    auto dssId = generateDssId(tx, opts.certMetaRepo, randomGenerator);
    CertMeta meta = {
        .containerId = containerId,
        .dssId = dssId,
    };
    opts.certMetaRepo->save(tx, meta);
    return meta;
}

}
