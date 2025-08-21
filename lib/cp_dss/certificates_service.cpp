#include "certificates_service.h"

#include <QJsonObject>

#include <lib/core/logger.h>
#include <lib/core/requests_watch_dog.h>
#include <lib/core/std_tools.h>
#include <lib/crypto/asn1_parser.h>
#include <lib/crypto/cert_info_fetcher.h>
#include <lib/crypto/digest.h>
#include <lib/crypto/provider.h>
#include <lib/db/connection.h>
#include <lib/key_containers/key_containers.h>

using namespace std;
using namespace Core::Json;

CLASS_LOGGER(CpDss::CertificatesService)

namespace CpDss {

namespace {
IntID generateDssId(const ContextPtr& ctx, const DB::ROTransactionPtr& tx,
    const CertMetaRepositoryNNPtr& certMetaRepository, std::mt19937& randomGenerator)
{
    int iterations = 0;
    int iterationsLimit = 100;
    uniform_int_distribution<IntID> distrib(0, numeric_limits<IntID>::max());
    while (iterations++ < iterationsLimit) {
        auto dssIdCandidate = distrib(randomGenerator);
        if (!certMetaRepository->existsByDssID(ctx, tx, dssIdCandidate))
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

SubjectNameComponent parseSubjectNamePart(const QString& name)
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

std::vector<SubjectNameComponent> parseSubjectName(const Crypto::X500Name& name)
{
    std::map<QString, int> orders = {
        { "2.5.4.3", 0 },
        { "2.5.4.4", 1 },
        { "2.5.4.42", 2 },
        { "2.5.4.6", 3 },
        { "2.5.4.8", 4 },
        { "2.5.4.7", 5 },
        { "2.5.4.9", 6 },
        { "2.5.4.10", 7 },
        { "2.5.4.11", 8 },
        { "2.5.4.12", 9 },
        { "1.2.643.100.1", 10 },
        { "1.2.643.100.3", 11 },
        { "1.2.643.3.131.1.1", 12 },
        { "1.2.643.100.4", 13 },
        { "1.2.840.113549.1.9.1", 14 },
        { "1.3.6.1.4.1.311.25.1", 17 },
        { "2.5.4.43", 18 },
        { "1.2.643.2.2.44.5", 22 },
        { "1.2.643.100.5", 23 },
        { "1.3.6.1.4.1.311.20.2.3", 24 },
        { "1.2.840.113549.1.9.2", 25 },
    };

    return name >> mapToVector([&](const Crypto::X500NamePart& p) {
        auto it = orders.find(p.oid);
        if (it == orders.end())
            throw Core::InternalErrorException(QString("<9943fe59> Order not found for oid: %1").arg(p.oid));
        return SubjectNameComponent {
            .isRequired = false,
            .order = it->second,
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

Certificate makeCertificate(const ContextPtr& ctx, const CertMeta& certMeta,
    const Crypto::CertInfoFetcher::Info& certInfo, const Crypto::DigestNNPtr& dgst,
    const KeyContainers::KeyContainer& kc)
{
    auto thumbprint = dgst->calc(ctx, Crypto::Digest::Algorithm::SHA1, certInfo.body);
    return {
        .id = certMeta.dssId,
        .dName = certInfo.subject,
        .subjectName = parseSubjectName(certInfo.subjectName),
        .issuerName = parseSubjectName(certInfo.issuerName),
        .thumbprint = thumbprint.toHex().toUpper(),
        .validFrom = static_cast<int>(certInfo.notBefore.toSecsSinceEpoch()),
        .validTo = static_cast<int>(certInfo.notAfter.toSecsSinceEpoch()),
        .certificateBase64 = certInfo.body.toBase64(),
        .certificateAuthorityID = 7, // TODO
        .cspID = "c098bac5-75d1-4169-a216-1a2606b8d6ed", // TODO: Это groupID из policy CSPsPolicy
        .hashAlgorithms = getHashesForCert(certInfo),
        .privateKeyNotAfter = certInfo.notAfter, // TODO: Найти способ получить из приватного ключа
        .privateKeyNotBefore = certInfo.notBefore, // TODO: Найти способ получить из приватного ключа
        .hasPin = false, // certInfo.hasPin, // у нас PIN интерактивно не запрашивается
        .friendlyName = kc.name,
        .certificateType = Certificate::Type::ServerSide,
        .storage = Certificate::KeyStorageType::Server,
        .storageInfo = { Certificate::ServerKeyStorageInfo {} },
        .remainingPinAttempts = 10, // TODO
        .serialNumber = certInfo.serial.toHex().toUpper(),
        .userId = kc.userInfoId ? *kc.userInfoId : QString(),

    };
}

std::vector<Certificate> CertificatesService::getList(const ContextPtr& ctx)
{
    vector<Certificate> res;
    auto keyContainers = opts.keyContainersService->findAll(ctx);
    auto cif = opts.cryptoProvider->getCertInfoFetcher();
    auto dgst = opts.cryptoProvider->getDigest();

    qDebug(log) << ctx << "<532f5e08> Get cert info for" << keyContainers.size() << "containers";

    map<Id, Crypto::CertInfoFetcher::Info> certInfos;
    for (const auto& kc : keyContainers) {
        try {
            certInfos[kc.id] = cif->get(ctx, kc.id);
            Core::RequestsWatchDog::requestHearthBeat(ctx);
        } catch (const std::exception& e) {
            qCCritical(log).noquote() << ctx << "<867c61ba>" << Core::exceptionToString(e);
        }
    }

    qDebug(log) << ctx << "<b3e66070> Get cert meta for containers";

    DB::runWithRWTransaction(opts.dbConnection, [&](const DB::RWTransactionPtr& tx) {
        for (const auto& kc : keyContainers) {
            auto certInfoIt = certInfos.find(kc.id);
            Core::RequestsWatchDog::requestHearthBeat(ctx);
            if (certInfoIt == certInfos.end())
                continue;
            auto certMeta = getCertMetaByContainerId(ctx, tx, kc.id);
            res.push_back(makeCertificate(ctx, certMeta, certInfoIt->second, dgst, kc));
        }
    });

    qDebug(log) << ctx << "<bcdd8cd8> Done";

    return res;
}

std::optional<Certificate> CertificatesService::findByDssId(const ContextPtr& ctx, const IntID& id)
{
    auto certMeta = DB::runWithROTransaction(
        opts.dbConnection.as_nullable(), [&](const auto& tx) { return opts.certMetaRepo->findByDssID(ctx, tx, id); });
    if (!certMeta.has_value())
        return nullopt;

    auto dgst = opts.cryptoProvider->getDigest();
    auto cif = opts.cryptoProvider->getCertInfoFetcher();

    auto kc = opts.keyContainersService->findById(ctx, certMeta->containerId);
    if (!kc.has_value())
        return nullopt;

    auto certInfo = cif->get(ctx, kc->id);
    return makeCertificate(ctx, *certMeta, certInfo, dgst, *kc);
}

CertificatesService::PinValidateResult CertificatesService::pinValidate(const ContextPtr& ctx, const IntID& id)
{
    return {
        .isValid = true,
        .remaining = -1,
    };
}

CertMeta CertificatesService::getCertMetaByContainerId(
    const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const Id& containerId)
{
    auto metaOpt = opts.certMetaRepo->find(ctx, tx, containerId);
    if (metaOpt.has_value())
        return metaOpt.value();

    auto dssId = generateDssId(ctx, tx, opts.certMetaRepo, randomGenerator);
    CertMeta meta = {
        .containerId = containerId,
        .dssId = dssId,
    };
    opts.certMetaRepo->save(ctx, tx, meta);
    return meta;
}

}
