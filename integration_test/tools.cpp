#include "tools.h"

#include <QElapsedTimer>
#include <QNetworkReply>

using namespace QtPromise;

bool getEnvVar(const char* name, QVariant& out)
{
    auto v = std::getenv(name);
    if (!v)
        return false;
    out = QString::fromLocal8Bit(v);
    return true;
}

#define xstr(s) str(s)
#define str(s) #s

QString getResourceFilePath(const QString& name) { return QString::fromLocal8Bit(xstr(RESOURCES_DIR)) + "/" + name; }

static const QString baseUrl = "http://localhost:9000";

void runWithApp(const std::function<void()>& initBlock)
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

        success = waitFor(QtPromise::connect(reply, &QNetworkReply::finished)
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

std::shared_ptr<SignerRunContext> runSigner(QNetworkAccessManager& manager, int shutdownTimeout)
{
    auto proc = std::make_shared<QProcess>();

    auto signerBinary = requireEnv<QString>("SIGNER_BINARY");
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("SIGNER_PORT", "9000");
    env.insert("SIGNER_SHUTDOWN_TIMEOUT", QString::number(shutdownTimeout));
    proc->setProcessEnvironment(env);
    auto args = QStringList() << "-c" << getResourceFilePath("config.yml");
    proc->start(signerBinary, args);

    waitFor(QtPromise::connect(proc.get(), &QProcess::started, &QProcess::errorOccurred));

    waitForSignerIsUp(10000, manager);

    return std::shared_ptr<SignerRunContext>(new SignerRunContext {
        baseUrl, proc, QPromise<ProcessResult>([proc](const QPromiseResolve<ProcessResult>& resolve) {
            void (QProcess::*finished)(int, QProcess::ExitStatus) = &QProcess::finished;
            QObject::connect(proc.get(), finished, [resolve, proc](int exitCode, QProcess::ExitStatus exitStatus) {
                auto stdout = proc->readAllStandardOutput();
                auto stderr = proc->readAllStandardError();
                resolve(ProcessResult { exitCode, exitStatus, stdout, stderr });
            });
        }) });
}

void pause(int ms) { waitFor(QtPromise::resolve(true).delay(ms)); }
