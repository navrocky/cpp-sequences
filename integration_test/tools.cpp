#include "tools.h"

#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QHttpPart>
#include <QNetworkReply>
#include <QRegularExpression>

#include <lib/3rdparty/catch/catch.hpp>
#include <lib/test/await.h>

using namespace std;
using namespace QtPromise;

bool getEnvVar(const char* name, QVariant& out)
{
    auto v = getenv(name);
    if (!v)
        return false;
    out = QString::fromLocal8Bit(v);
    return true;
}

#define xstr(s) str(s)
#define str(s) #s

QString getResourceFilePath(const QString& name) { return QString::fromLocal8Bit(xstr(RESOURCES_DIR)) + "/" + name; }

QByteArray readResource(const QString& name)
{
    QFile f(getResourceFilePath(name));
    if (!f.open(QFile::ReadOnly))
        throw Core::InternalErrorException(QString("<cc8036bb> Cannot read resource: %1").arg(name));
    auto data = f.readAll();
    if (f.error() != QFileDevice::NoError) {
        throw Core::InternalErrorException(QString("<631617cc> File reading error: %1").arg(f.errorString()));
    }
    return data;
}

const char* HTTP_BASE_URL = "http://localhost:9000";
const char* HTTPS_BASE_URL = "https://localhost:9000";

void runWithApp(const function<void()>& initBlock)
{
    int argc = 0;
    QCoreApplication app(argc, nullptr);
    initBlock();
}

void waitForSignerIsUp(std::shared_ptr<QProcess> proc, int timeout, QNetworkAccessManager& manager, bool useSSL)
{
    bool success = false;
    QElapsedTimer timer;
    timer.start();
    while (!success) {
        if (proc->state() == QProcess::NotRunning) {
            throw Core::InternalErrorException(
                QString("<7e3e5106> Signer unexpectedly finished with with exit code: %1").arg(proc->exitCode()));
        }

        if (timer.elapsed() > timeout)
            throw Core::InternalErrorException("<ae3b989a> Signer starting timeout");

        QSslConfiguration sslConf;

        if (useSSL) {
            auto rootCACert = readResource("rootCA.crt.pem");
            QSslCertificate cert(rootCACert);
            sslConf.addCaCertificate(cert);
        }

        QNetworkRequest request(QUrl(QString("%1/healthcheck").arg(useSSL ? HTTPS_BASE_URL : HTTP_BASE_URL)));
        auto reply = await(makePromise(manager.get(request)), timeout);

        auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        success = reply->error() == QNetworkReply::NoError && status == 200;

        if (!success) {
            QtPromise::resolve().delay(100).wait();
        }

        reply->deleteLater();
    }
}

SignerRunContextPtr runSigner(QNetworkAccessManager& manager, const SignerOptions& opts)
{
    bool useExternal = false;
    getEnv("SIGNER_USE_EXTERNAL", useExternal);

    if (useExternal) {
        return std::make_shared<SignerRunContext>(SignerRunContext {
            .baseUrl = HTTP_BASE_URL,
            .resultPromise = QPromise<ProcessResult>::resolve(ProcessResult {
                .exitCode = 0,
                .exitStatus = QProcess::NormalExit,
            }),
        });
    }
    auto proc = make_shared<QProcess>();
    QString signerBinary = QString("%1/app/signer").arg(xstr(BUILD_DIR));
    getEnv("SIGNER_BINARY", signerBinary);
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("SIGNER_PORT", "9000");
    env.insert("SIGNER_SHUTDOWN_TIMEOUT", QString::number(opts.shutdownTimeout));
    env.insert("SIGNER_CONFIG_RELOAD_INTERVAL", "100");

    if (opts.useSSL) {
        env.insert("SIGNER_SSL_CERT_PATH", getResourceFilePath("localhost.crt.pem"));
        env.insert("SIGNER_SSL_KEY_PATH", getResourceFilePath("localhost.key.pem"));
    }

    for (const auto& p : opts.customEnv) {
        env.insert(p.first, p.second);
    }

    proc->setProcessEnvironment(env);

    auto configFullPath = QFileInfo(opts.config).isAbsolute() ? opts.config : getResourceFilePath(opts.config);

    auto args = QStringList() << "-c" << configFullPath;
    proc->start(signerBinary, args);

    await(QtPromise::connect(proc.get(), &QProcess::started, &QProcess::errorOccurred));
    try {
        waitForSignerIsUp(proc, 10000, manager, opts.useSSL);
    } catch (...) {
        qCritical() << "<11b8c9cb> stdout: " << proc->readAllStandardOutput();
        qCritical() << "<7c4d8c33> stderr: " << proc->readAllStandardError();
        throw;
    }

    return SignerRunContextPtr(new SignerRunContext { opts.useSSL ? HTTPS_BASE_URL : HTTP_BASE_URL, proc,
        QPromise<ProcessResult>([proc](const QPromiseResolve<ProcessResult>& resolve) {
            void (QProcess::*finished)(int, QProcess::ExitStatus) = &QProcess::finished;
            QObject::connect(proc.get(), finished, [resolve, proc](int exitCode, QProcess::ExitStatus exitStatus) {
                auto stdout = proc->readAllStandardOutput();
                auto stderr = proc->readAllStandardError();
                resolve(ProcessResult { exitCode, exitStatus, stdout, stderr });
            });
        }) });
}

void pause(int ms) { await(QtPromise::resolve(true).delay(ms)); }

QPromise<QNetworkReply*> makePromise(QNetworkReply* reply)
{
    return QPromise<QNetworkReply*>([reply](const QPromiseResolve<QNetworkReply*>& resolve) {
        QObject::connect(reply, &QNetworkReply::finished, [resolve, reply]() { resolve(reply); });
    });
}

QNetworkReply* checkForSuccess(QNetworkReply* finishedReply)
{
    if (finishedReply->error() != QNetworkReply::NoError)
        throw Core::InternalErrorException(QString("<262dff91> Http request finished with error: %1. Body: %2")
                                               .arg(finishedReply->errorString())
                                               .arg(QString::fromUtf8(finishedReply->readAll())));
    auto status = finishedReply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (status != 200)
        throw Core::InternalErrorException(QString("<4b04a815> Http request finished with status: %1").arg(status));
    return finishedReply;
}

QNetworkReply* awaitAndCheckForSuccess(QNetworkReply* reply) { return checkForSuccess(await(makePromise(reply))); }

ProcessResult SignerRunContext::shutdown()
{
    if (!proc)
        return {
            .exitCode = 0,
            .exitStatus = QProcess::NormalExit,
        };
    proc->terminate();
    try {
        return await(resultPromise);
    } catch (...) {
        proc->kill();
        return await(resultPromise);
    }
}

void runWithSigner(
    const SignerOptions& opts, const std::function<void(const SignerRunContextPtr&, QNetworkAccessManager&)>& block)
{
    runWithApp([&block, &opts]() {
        QNetworkAccessManager manager;
        if (opts.useSSL) {
            auto rootCACert = readResource("rootCA.crt.pem");
            QSslCertificate cert(rootCACert);
            QSslConfiguration conf;
            conf.addCaCertificate(cert);
            manager.connectToHostEncrypted("localhost", 9000, conf);
        }
        auto ctx = runSigner(manager, opts);
        try {
            block(ctx, manager);

            auto result = ctx->shutdown();
            if (result.exitCode != 0 || result.exitStatus != QProcess::NormalExit) {
                qCritical().nospace() << "<17cd3490> Signer stopped abnormally with code=" << result.exitCode
                                      << ", status=" << result.exitStatus;
                qCritical() << "<39445b27> stdout:" << result.stdout;
                qCritical() << "<631f502c> stderr:" << result.stderr;
            }

        } catch (const std::exception& e) {
            auto result = ctx->shutdown();
            qCritical() << "<3d0d91b4> Block execution error:" << e.what();
            qCritical() << "<6854f693> stdout:" << result.stdout;
            qCritical() << "<98bc6107> stderr:" << result.stderr;
            throw;
        }
    });
}

void setBasicAuth(QNetworkRequest& r, const QString& username, const QString& password)
{
    auto value
        = QString("Basic %1").arg(QString::fromUtf8(QString("%1:%2").arg(username, password).toUtf8().toBase64()));
    r.setRawHeader("Authorization", value.toUtf8());
}

void setDefaultBasicAuth(QNetworkRequest& r) { setBasicAuth(r, "admin", "123456"); }

void waitForTrue(const std::function<bool()>& block, int timeout)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < timeout) {
        if (block())
            return;
        QThread::usleep(50000);
    }
    throw Core::InternalErrorException("<9f759c73> Timeout reached");
}

void copyFile(const QString& from, const QString& to)
{
    QFile f(to);
    if (f.exists())
        f.remove();
    if (!QFile::copy(from, to))
        throw Core::InternalErrorException(QString("<16f53baa> Copy failed from \"%1\" to \"%2\"").arg(from, to));
}

void addFormDataStringParameter(QHttpMultiPart* mp, const QString& name, const QString& value)
{
    QHttpPart part;
    part.setHeader(QNetworkRequest::ContentDispositionHeader, QVariant(QString("form-data; name=\"%1\"").arg(name)));
    part.setBody(value.toUtf8());
    mp->append(part);
}

void addFormDataFileParameter(
    QHttpMultiPart* mp, const QString& name, const QString& fileName, const QByteArray& content)
{
    QHttpPart part;
    part.setHeader(QNetworkRequest::ContentTypeHeader, QVariant("application/octet-stream"));
    part.setHeader(QNetworkRequest::ContentDispositionHeader,
        QVariant(QString("form-data; name=\"%1\"; filename=\"%2\"").arg(name, fileName)));
    part.setBody(content);
    mp->append(part);
}

bool isValidId(const QString& id)
{
    static QRegularExpression rx("^[0-9a-f]{32}$");
    return rx.match(id).hasMatch();
}

void runWithSigner(
    const QString& config, const std::function<void(const SignerRunContextPtr&, QNetworkAccessManager&)>& block)
{
    runWithSigner({ .config = config }, block);
}
