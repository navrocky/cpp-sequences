#include "smev3_signer.h"

#include "document.h"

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



    //    doc.

    //    doc.canonicalize()
    return "";
}

}
