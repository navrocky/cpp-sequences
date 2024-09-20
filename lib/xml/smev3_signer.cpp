#include "smev3_signer.h"

#include <map>

#include <QLoggingCategory>
#include <QRegularExpression>
#include <QUrl>

#include <lib/core/exception.h>
#include <lib/crypto/cert_info_fetcher.h>
#include <lib/crypto/digest.h>
#include <lib/crypto/provider.h>
#include <lib/crypto/signer.h>

#include "c14n_transform.h"
#include "document.h"
#include "remove_formatting_transform.h"
#include "smev3_transform.h"
#include "xpath.h"

namespace XML {

namespace {

// Q_LOGGING_CATEGORY(log, "Smev3Signer")

struct SignatureAlgAssociations {
    QString oid;
    Crypto::Digest::Algorithm hashAlg;
    String signatureAlgUrn;
    String digestAlgUrn;
};

static const char* GOST_SIGN_2012_256_OID = "1.2.643.7.1.1.3.2";
static const char* GOST_SIGN_2012_512_OID = "1.2.643.7.1.1.3.3";

static const String XML_DSIG_NS = "http://www.w3.org/2000/09/xmldsig#";
static const String TRANSFORM_C14N_EXCL_OMIT_COMMENTS = "http://www.w3.org/2001/10/xml-exc-c14n#";
static const String SMEV_TRANSFORM_ALGORITHM_URN = "urn://smev-gov-ru/xmldsig/transform";

static const std::vector<SignatureAlgAssociations> signatureAlgAssociations = {
    { GOST_SIGN_2012_256_OID, Crypto::Digest::Algorithm::GOST_3411_2012_256,
        "urn:ietf:params:xml:ns:cpxmlsec:algorithms:gostr34102012-gostr34112012-256",
        "urn:ietf:params:xml:ns:cpxmlsec:algorithms:gostr34112012-256" },
    { GOST_SIGN_2012_512_OID, Crypto::Digest::Algorithm::GOST_3411_2012_256,
        "urn:ietf:params:xml:ns:cpxmlsec:algorithms:gostr34102012-gostr34112012-512",
        "urn:ietf:params:xml:ns:cpxmlsec:algorithms:gostr34112012-512" },
};

const SignatureAlgAssociations& getSignatureAlgAssociation(const QString& sigAlgOid)
{
    auto it = std::find_if(signatureAlgAssociations.cbegin(), signatureAlgAssociations.cend(),
        [&sigAlgOid](const SignatureAlgAssociations& a) { return a.oid == sigAlgOid; });
    if (it == signatureAlgAssociations.end())
        throw Core::IllegalArgumentException(QString("<20a6b5d9> Unsupported signature algorithm: %1").arg(sigAlgOid));
    return *it;
}

const SignatureAlgAssociations& getSignatureAlgAssociationByDigestAlgUrn(const String& digestAlgUrn)
{
    auto it = std::find_if(signatureAlgAssociations.cbegin(), signatureAlgAssociations.cend(),
        [&digestAlgUrn](const SignatureAlgAssociations& a) { return a.digestAlgUrn == digestAlgUrn; });
    if (it == signatureAlgAssociations.end())
        throw Core::IllegalArgumentException(
            QString("<a623a4e1> Unsupported digest algorithm: %1").arg(digestAlgUrn.toQString()));
    return *it;
}

Element findNodeByReference(const Document& doc, const QString& uri)
{
    QUrl url(uri);
    auto elemId = url.fragment();
    if (elemId.isNull())
        throw Core::IllegalArgumentException(QString("<153c4932> Invalid reference format: %1").arg(uri));
    return doc.findElementById(elemId);
}

Element buildSignedInfoElement(
    const Document& doc, String references, String digestValue, const SignatureAlgAssociations& sigAlg)
{
    Element signedInfoEL = doc.createElementNS(XML_DSIG_NS, "ds:SignedInfo");
    Element canonEL = doc.createElement("ds:CanonicalizationMethod");
    canonEL.setAttr("Algorithm", TRANSFORM_C14N_EXCL_OMIT_COMMENTS);
    signedInfoEL.appendChild(std::move(canonEL));
    Element signMethodElement = doc.createElement("ds:SignatureMethod");
    signMethodElement.setAttr("Algorithm", sigAlg.signatureAlgUrn);
    signedInfoEL.appendChild(std::move(signMethodElement));

    Element refEL = doc.createElement("ds:Reference");
    refEL.setAttr("URI", references);

    auto createTransformElem = [&doc](const String& alg) {
        auto transformEL = doc.createElement("ds:Transform");
        transformEL.setAttr("Algorithm", alg);
        return transformEL;
    };

    Element transformsEL = doc.createElement("ds:Transforms");
    transformsEL.appendChild(createTransformElem(TRANSFORM_C14N_EXCL_OMIT_COMMENTS));
    transformsEL.appendChild(createTransformElem(SMEV_TRANSFORM_ALGORITHM_URN));

    refEL.appendChild(std::move(transformsEL));

    Element digestMethodEL = doc.createElement("ds:DigestMethod");
    digestMethodEL.setAttr("Algorithm", sigAlg.digestAlgUrn);
    refEL.appendChild(std::move(digestMethodEL));

    Element digestValueEL = doc.createElement("ds:DigestValue");
    digestValueEL.appendChild(doc.createTextNode(digestValue));
    refEL.appendChild(std::move(digestValueEL));

    signedInfoEL.appendChild(std::move(refEL));
    return signedInfoEL;
}

Element buildKeyInfoElement(const ContextPtr& ctx, const Document& doc,
    const Crypto::CertInfoFetcher::Info& certInfo, const QString& certAlias)
{
    Element keyInfoEL = doc.createElement("ds:KeyInfo");
    Element x509DataEL = doc.createElement("ds:X509Data");
    Element x509CertificateEL = doc.createElement("ds:X509Certificate");

    auto certPem = certInfo.body.toBase64();

    x509CertificateEL.appendChild(doc.createTextNode(certPem));
    x509DataEL.appendChild(std::move(x509CertificateEL));
    keyInfoEL.appendChild(std::move(x509DataEL));
    return keyInfoEL;
}

Element buildXmlDSig(const ContextPtr& ctx, const Document& doc, const String& references, const String& digestValue,
    const SignatureAlgAssociations& sigAlgAssoc, const Crypto::SignerPtr& signer,
    const Crypto::CertInfoFetcher::Info& certInfo, const QString& certAlias)
{
    Element signedInfoEL = buildSignedInfoElement(doc, references, digestValue, sigAlgAssoc);

    Transforms transforms;
    transforms.add<C14NTransform>();

    auto tmpDoc = Document::create();
    tmpDoc.setRootElement(signedInfoEL.clone());
    auto signatureData = transforms.transform(tmpDoc.getRootElement());
    auto signatureValue = signer->sign(ctx, signatureData, certAlias).toBase64();

    Element signatureValueEL = doc.createElement("ds:SignatureValue");
    signatureValueEL.appendChild(doc.createTextNode(signatureValue));

    Element sigEL = doc.createElementNS(XML_DSIG_NS, "ds:Signature");
    sigEL.appendChild(std::move(signedInfoEL));
    sigEL.appendChild(std::move(signatureValueEL));
    sigEL.appendChild(buildKeyInfoElement(ctx, doc, certInfo, certAlias));
    return sigEL;
}

}

Smev3Signer::Smev3Signer(const Crypto::ProviderNNPtr& provider)
    : provider(provider)
{
}

QByteArray Smev3Signer::sign(const ContextPtr& ctx,
                             const QByteArray& xml,
                             const QString& references,
                             const QString& target,
                             const QString& cert,
                             Algorithm algorithm)
{
    if (algorithm != Algorithm::XMLDSigSmev)
        throw Core::TODOException("<1196f7b4> Signing modes other than Smev is not supported");

    auto doc = Document::readFromByteArray(xml);

    auto elem = findNodeByReference(doc, references);
    if (elem.isNull())
        throw Core::NotFoundException(QString("<99aff8c7> Element not found by reference: %1").arg(references));

    Transforms transforms;
    transforms.add<C14NTransform>();
    transforms.add<Smev3Transform>();
    auto toSign = transforms.transform(elem);

    const auto& certInfo = provider->getCertInfoFetcher()->get(ctx, cert);
    auto sigAlgOid = certInfo.signatureAlgOid;

    const auto& sigAlgAssoc = getSignatureAlgAssociation(sigAlgOid);

    auto digestValue = provider->getDigest()->calc(ctx, sigAlgAssoc.hashAlg, toSign).toBase64();

    auto targetElems = XPath(doc).evaluate(target).asNodeSet();
    if (targetElems.empty())
        throw Core::IllegalArgumentException(QString("<f6759c6b> Cannot find any nodes by XPath: %1").arg(target));
    for (auto& targetEL : targetElems) {
        targetEL.appendChild(buildXmlDSig(
            ctx, doc, references, digestValue, sigAlgAssoc, provider->getSigner(), certInfo, cert));
    }

    return doc.toByteArray();
}

void verifyDigestOfReference(const ContextPtr& ctx, const Crypto::ProviderNNPtr& provider, const Document& doc,
    XPath& xpath, const Element& signedInfoNode)
{
    xpath.setContextNode(signedInfoNode);
    auto refNode = xpath.evaluate("ds:Reference").asSingleNode();
    auto referenceURI = refNode.requireAttr("URI").toQString();

    auto elem = findNodeByReference(doc, referenceURI);
    if (elem.isNull())
        throw Core::NotFoundException(QString("<1d5cb7c1 Element not found by reference: %1").arg(referenceURI));

    xpath.setContextNode(refNode);

    Transforms transforms;

    for (const auto& n : xpath.evaluate("ds:Transforms/ds:Transform").asNodeSet()) {
        const auto& alg = n.getAttr("Algorithm");
        if (alg == TRANSFORM_C14N_EXCL_OMIT_COMMENTS) {
            transforms.add<C14NTransform>();
        } else if (alg == SMEV_TRANSFORM_ALGORITHM_URN) {
            transforms.add<Smev3Transform>();
        } else {
            throw Core::IllegalArgumentException(
                QString("<119dafc5> Unsupported transform algorithm: %1").arg(alg.toQString()));
        }
    }

    auto transformed = transforms.transform(elem);

    auto digestAlg = xpath.evaluate("ds:DigestMethod").asSingleNode().requireAttr("Algorithm");
    auto originalDigestValue = xpath.evaluate("ds:DigestValue/text()").asSingleNode().requireText();

    auto sigAlgAssoc = getSignatureAlgAssociationByDigestAlgUrn(digestAlg);
    auto calculatedDigestValue
        = String(provider->getDigest()->calc(ctx, sigAlgAssoc.hashAlg, transformed).toBase64());
    if (originalDigestValue != calculatedDigestValue)
        throw Core::IllegalArgumentException("<90bbe83a> Digest is not valid");
}

void verifySignature(
    const ContextPtr& ctx, const Crypto::ProviderNNPtr& provider, XPath& xpath, const Element& signatureNode)
{
    xpath.setContextNode(signatureNode);

    auto signedInfoNode = xpath.evaluate("ds:SignedInfo").asSingleNode();

    auto signatureValueBase64 = xpath.evaluate("ds:SignatureValue/text()").asSingleNode().requireText().toQByteArray();
    auto signatureValue = QByteArray::fromBase64(signatureValueBase64);
    auto x509ertBase64 = xpath.evaluate("ds:KeyInfo/ds:X509Data/ds:X509Certificate/text()")
                             .asSingleNode()
                             .requireText()
                             .toQByteArray();
    auto x509Cert = QByteArray::fromBase64(x509ertBase64);

    Document doc(signedInfoNode.getDocument(), false);

    Transforms transforms;
    transforms.add<C14NTransform>();
    transforms.add<RemoveFormattingTransform>();

    auto signatureData = transforms.transform(signedInfoNode);
    if (!provider->getSigner()->verify(ctx, signatureData, signatureValue, x509Cert))
        throw Core::IllegalArgumentException("<2827be68> Signature is not valid");
}

bool Smev3Signer::verify(const ContextPtr& ctx, const QByteArray& xml)
{
    auto doc = Document::readFromByteArray(xml);
    XPath xpath(doc);
    xpath.registerNS("ds", XML_DSIG_NS);

    auto signatureNodes = xpath.evaluate("//ds:Signature").asNodeSet();

    for (const auto& signatureNode : signatureNodes) {
        xpath.setContextNode(signatureNode);
        auto signedInfoNode = xpath.evaluate("ds:SignedInfo").asSingleNode();
        verifyDigestOfReference(ctx, provider, doc, xpath, signedInfoNode);

        verifySignature(ctx, provider, xpath, signatureNode);
    }

    return true;
}

}
