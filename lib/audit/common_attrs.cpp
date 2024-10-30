// clazy:excludeall=non-pod-global-static

#include "common_attrs.h"

namespace Audit {
namespace CommonAttrs {

AUDIT_DEFINE_ATTR(ID, "Идентификатор", AttrType::STRING)
AUDIT_DEFINE_ATTR(CERT_ALIAS, "Имя сертификата", AttrType::STRING)
AUDIT_DEFINE_ATTR(DIGEST_ALGORITHM, "ХЭШ алгоритм", AttrType::STRING)
AUDIT_DEFINE_ATTR(SIGN_ALGORITHM, "Алгоритм подписи", AttrType::STRING)
AUDIT_DEFINE_ATTR(REFERENCES, "Ссылки", AttrType::STRING)
AUDIT_DEFINE_ATTR(TARGET, "Целевой блок", AttrType::STRING)

}
}
