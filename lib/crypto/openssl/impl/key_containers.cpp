#include "key_containers.h"

#include <lib/core/exception.h>
#include <lib/core/std_tools.h>

#include "../../blob_format_detector.h"
#include "../../pem_parser.h"
#include "private_key.h"
#include "x509_certificate.h"

namespace Crypto {
namespace OpenSSL {
namespace Impl {

namespace {

const char* KEY_FILE_NAME = "key.pem";
const char* CERT_FILE_NAME = "cert.pem";

bool isCert(const QByteArray& ba) { return X509Certificate::isPEMCert(ba); }

bool isKey(const QByteArray& ba) { return PrivateKey::isPEMKey(ba); }

bool isP12(const QByteArray& ba) { return false; }

void validateKeyCertCounts(const std::vector<KeyContainer::File>& files)
{
    int certCount = 0;
    int keyCount = 0;
    for (const auto& f : files) {
        if (f.name == KEY_FILE_NAME)
            keyCount++;
        else if (f.name == CERT_FILE_NAME)
            certCount++;
        else
            throw Core::InternalErrorException("<3f8dffc2>");
    }
    if (certCount == 0)
        throw Core::IllegalArgumentException("<287e9cb7> Certificate file not found");
    if (certCount > 1)
        throw Core::IllegalArgumentException("<287e9cb7> Container cannot contain more than one certificate");
    if (keyCount > 1)
        throw Core::IllegalArgumentException("<9d336b9d> Container cannot contain more than one private key");
}

}

void KeyContainers::validate(const ContextPtr& ctx, KeyContainer& keyContainer) const
{
    // Определяем по содержимому формат ключа и сертификата.
    // Возможно что ключ и сертификат в формате DER

    auto generateNameByBody = [](const QString& name, const QByteArray& ba) {
        if (isKey(ba)) {
            return KEY_FILE_NAME;
        } else if (isCert(ba)) {
            return CERT_FILE_NAME;
        } else {
            throw Core::InternalErrorException(QString("<f7f891ad> Unsupported PEM item: %1").arg(name));
        }
    };

    // первый этап: конвертируем PEM в DER
    std::vector<KeyContainer::File> validatedFiles;
    for (const auto& f : keyContainer.files) {
        auto format = BlobFormatDetector::detect(f.body);
        switch (format) {
            case BlobFormatDetector::Format::PEM: {
                auto items = PEMParser::parse(f.body);
                if (items.size() > 1) {
                    int i = 0;
                    for (const auto& pemItem : items) {
                        auto body = PEMParser::write({ pemItem });
                        validatedFiles.push_back({
                            .name = generateNameByBody(QString("%1:%2").arg(f.name).arg(i), body),
                            .body = body,
                        });
                    }
                } else {
                    validatedFiles.push_back({
                        .name = generateNameByBody(f.name, f.body),
                        .body = f.body,
                    });
                }
                break;
            }
            case BlobFormatDetector::Format::DER: {
                if (isP12(f.body)) {
                    // FIXME: Реализовать распаковку p12
                    throw Core::TODOException("<d997dd6f>");
                } else {
                    // FIXME: тут немного некрасивый способ определить ключ это или сертификат, по хорошему надо найти
                    //        функции в OpenSSL которые читают ключ и сертификат из формата DER.
                    auto pemKey = PEMParser::write({ PEMItem { .type = "PRIVATE KEY", .body = f.body } });
                    auto pemCert = PEMParser::write({ PEMItem { .type = "CERTIFICATE", .body = f.body } });
                    if (isKey(pemKey)) {
                        validatedFiles.push_back({
                            .name = KEY_FILE_NAME,
                            .body = pemKey,
                        });
                    } else if (isCert(pemCert)) {
                        validatedFiles.push_back({
                            .name = CERT_FILE_NAME,
                            .body = pemCert,
                        });
                    } else {
                        throw Core::InternalErrorException(QString("<6897ff1a> Unsupported DER file: %1").arg(f.name));
                    }
                }
                break;
            }
            case Crypto::BlobFormatDetector::Format::UNKNOWN:
            case Crypto::BlobFormatDetector::Format::ZIP:
                throw Core::InternalErrorException(QString("<cfeb9bd2> Unsupported format of file: %1").arg(f.name));
        }
    }

    validateKeyCertCounts(validatedFiles);

    keyContainer.files = validatedFiles;
}

void KeyContainers::remove(const ContextPtr& ctx, const KeyContainer& keyContainer) const
{
    // контейнеры не хранятся на файловой системе, ничего не делаем
}

std::vector<QString> KeyContainers::getRemovableFQCNs() { return std::vector<QString>(); }

void KeyContainers::validatePin(const ContextPtr& ctx, const QString& name, const QString& pin) const
{
    // TODO: Необходимо проверить PIN код
}
}
}
}
