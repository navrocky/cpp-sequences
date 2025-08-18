// clazy:excludeall=non-pod-global-static

#include "common_attrs.h"

namespace Audit {
namespace CommonAttrs {

AUDIT_DEFINE_ATTR(REQUEST_ID, "Идентификатор запроса", AttrType::STRING)
AUDIT_DEFINE_ATTR(CERT_ID, "Идентификатор ключа", AttrType::STRING)
AUDIT_DEFINE_ATTR(CERT_NAME, "Имя ключа", AttrType::STRING)
AUDIT_DEFINE_ATTR(CERT_NAME_ALIAS_ID, "Имя, псевдоним или ID ключа", AttrType::STRING)
AUDIT_DEFINE_ATTR(DIGEST_ALGORITHM, "Алгоритм хэш-функции", AttrType::STRING)
AUDIT_DEFINE_ATTR(SIGN_ALGORITHM, "Алгоритм подписи", AttrType::STRING)
AUDIT_DEFINE_ATTR(REFERENCES, "Ссылки", AttrType::STRING)
AUDIT_DEFINE_ATTR(TARGET, "Целевой блок", AttrType::STRING)
AUDIT_DEFINE_ATTR(DIGEST_HEX, "Хэш-значение (hex)", AttrType::STRING)
AUDIT_DEFINE_ATTR(DIGEST, "Хэш-значение (base64)", AttrType::STRING)
AUDIT_DEFINE_ATTR(CERT_SUBJECT, "Субъект (владелец)", AttrType::STRING)

}
}
