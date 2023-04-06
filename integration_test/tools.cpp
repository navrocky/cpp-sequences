#include "tools.h"

#include <QElapsedTimer>
#include <QNetworkReply>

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

static const QString baseUrl = "http://localhost:9000";

void runWithApp(const function<void()>& initBlock)
{
    int argc = 0;
    QCoreApplication app(argc, nullptr);
    initBlock();
}

void waitForSignerIsUp(int timeout, QNetworkAccessManager& manager)
{
    bool success = false;
    QElapsedTimer timer;
    timer.start();
    while (!success) {
        if (timer.elapsed() > timeout)
            throw Core::Exception("<ae3b989a> Signer starting timeout");

        QNetworkRequest request(QUrl(baseUrl + "/healthcheck"));
        auto reply = manager.get(request);

        success = await(QtPromise::connect(reply, &QNetworkReply::finished)
                            .then([reply]() {
                                auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
                                return reply->error() == QNetworkReply::NoError && status == 200;
                            })
                            .fail([]() { return false; }),
            timeout);

        if (!success) {
            QtPromise::resolve().delay(100).wait();
        }

        reply->deleteLater();
    }
}

shared_ptr<SignerRunContext> runSigner(QNetworkAccessManager& manager, int shutdownTimeout)
{
    auto proc = make_shared<QProcess>();

    auto signerBinary = requireEnv<QString>("SIGNER_BINARY");
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("SIGNER_PORT", "9000");
    env.insert("SIGNER_SHUTDOWN_TIMEOUT", QString::number(shutdownTimeout));
    proc->setProcessEnvironment(env);
    auto args = QStringList() << "-c" << getResourceFilePath("config.yml");
    proc->start(signerBinary, args);

    await(QtPromise::connect(proc.get(), &QProcess::started, &QProcess::errorOccurred));

    waitForSignerIsUp(10000, manager);

    return shared_ptr<SignerRunContext>(new SignerRunContext {
        baseUrl, proc, QPromise<ProcessResult>([proc](const QPromiseResolve<ProcessResult>& resolve) {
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
        throw Core::Exception(
            QString("<262dff91> Http request finished with error: %1").arg(finishedReply->errorString()));
    auto status = finishedReply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (status != 200)
        throw Core::Exception(QString("<4b04a815> Http request finished with status: %1").arg(status));
    return finishedReply;
}

QNetworkReply* awaitAndCheckForSuccess(QNetworkReply* reply) { return checkForSuccess(await(makePromise(reply))); }
