#include "cert_meta_repository.h"

namespace CpDss {

CertMetaRepository::~CertMetaRepository() { }

bool operator==(const CertMeta& cm1, const CertMeta& cm2)
{
    return cm1.containerId == cm2.containerId && cm1.dssId == cm2.dssId;
}

}
