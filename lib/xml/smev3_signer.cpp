#include "smev3_signer.h"

#include <lib/core/exception.h>

#include "document.h"
#include "smev3_transform.h"

namespace XML {

Smev3Signer::Smev3Signer(const Crypto::SignerPtr& signer)
    : signer(signer)
{
}

QByteArray Smev3Signer::sign(const QByteArray& xml, const QString& references, const QString& target)
{
    auto doc = Document::readFromByteArray(xml);
    auto elem = doc.findElementById(references);
    auto canonicalized = doc.canonicalize(*elem);
    auto toSign = Smev3Transform().transform(canonicalized.toUtf8());
    
    throw Core::Exception("<4da69b3e> Not implemented");
}

}
