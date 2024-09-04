#pragma once

#include <map>
#include <memory>

#include <QNetworkAccessManager>
#include <QProcess>
#include <QString>
#include <QVariant>

#include <lib/3rdparty/qtpromise/src/qtpromise/qpromise.h>
#include <lib/core/exception.h>

QString getResourceFilePath(const QString& name);
QByteArray readResource(const QString& name);

bool getEnvVar(const char* name, QVariant& out);

template <typename T>
bool getEnv(const char* name, T& out)
{
    QVariant v;
    if (!getEnvVar(name, v))
        return false;
    out = v.value<T>();
    if (out == T())
        return false;
    return true;
}

template <typename T>
T requireEnv(const char* name)
{
    T v;
    if (getEnv(name, v))
        return v;
    else
        throw Core::Exception(
            Core::StdError::ArgumentRequired, QString("<557306b8> Env variable required: %1").arg(name));
}

template <typename T>
T await(const QtPromise::QPromise<T>& promise, int timeout = 10000)
{
    T result;
    std::string errorMessage;

    QEventLoop loop;

    promise.timeout(timeout)
        .then([&loop, &result](const T& value) {
            result = value;
            loop.exit();
        })
        .fail([&loop, &errorMessage](const QtPromise::QPromiseTimeoutException& e) {
            errorMessage = "<7a1a2a0a> Promise waiting timeout";
            loop.exit();
        })
        .fail([&loop, &errorMessage](const std::exception& e) {
            errorMessage = e.what();
            loop.exit();
        });

    loop.exec();

    if (!errorMessage.empty())
        throw std::runtime_error(errorMessage);

    return result;
}

struct ProcessResult {
    int exitCode;
    QProcess::ExitStatus exitStatus;
    QString stdout;
    QString stderr;
};

struct SignerRunContext {
    ~SignerRunContext()
    {
        if (proc) {
            if (proc->state() == QProcess::Running) {
                proc->terminate();
                QThread::msleep(500);
            }
            if (proc->state() == QProcess::Running) {
                qWarning() << "<d5bcd519> Signer not terminating after 500ms, so kill them";
                proc->kill();
                QThread::msleep(100);
            }
        }
    }

    QString baseUrl;
    std::shared_ptr<QProcess> proc;
    QtPromise::QPromise<ProcessResult> resultPromise;

    ProcessResult shutdown();
};
using SignerRunContextPtr = std::shared_ptr<SignerRunContext>;

void runWithApp(const std::function<void()>& initBlock);

struct SignerOptions {
    int shutdownTimeout = 1000;
    QString config = "config.yml";
    bool useSSL = false;
    std::map<QString, QString> customEnv = {};
};

SignerRunContextPtr runSigner(QNetworkAccessManager& manager, const SignerOptions& opts = SignerOptions());

void runWithSigner(
    const QString& config, const std::function<void(const SignerRunContextPtr&, QNetworkAccessManager&)>& block);

void runWithSigner(
    const SignerOptions& opts, const std::function<void(const SignerRunContextPtr&, QNetworkAccessManager&)>& block);

void pause(int ms);

using QNetworkReplyPtr = std::shared_ptr<QNetworkReply>;

QtPromise::QPromise<QNetworkReply*> makePromise(QNetworkReply* reply);

QNetworkReply* checkForSuccess(QNetworkReply* finishedReply);
QNetworkReply* awaitAndCheckForSuccess(QNetworkReply* reply);

void setBasicAuth(QNetworkRequest& r, const QString& username, const QString& password);
void setDefaultBasicAuth(QNetworkRequest& r);

void addFormDataStringParameter(QHttpMultiPart* mp, const QString& name, const QString& value);

void addFormDataFileParameter(
    QHttpMultiPart* mp, const QString& name, const QString& fileName, const QByteArray& content);

void waitForTrue(const std::function<bool()>& block, int timeout = 10000);

void copyFile(const QString& from, const QString& to);

bool isValidId(const QString& id);
