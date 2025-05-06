#pragma once

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QProcess>

#include <lib/core/not_null.h>
#include <lib/core/promise.h>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

class DssSlaveClient {
public:
    virtual ~DssSlaveClient() { }
    struct GetAgreeKeyRequest {
        QString fqcnKey;
        QStringList storeKeys;
        QByteArray publicKey;
        QByteArray ukm;
        QString pin;
    };

    struct GetAgreeKeyResponse {
        QByteArray agreeKey;
    };

    virtual Promise<GetAgreeKeyResponse> getAgreeKey(const GetAgreeKeyRequest& request) = 0;
};

class DssSlaveClientCommand : public QObject {
    Q_OBJECT
public:
    DssSlaveClientCommand(const QString& id);

    QString id;
    QJsonObject response;
    QString errorMessage;
    void finish(const QJsonObject& response);

signals:
    void finished();
};

using DssSlaveClientCommandPtr = std::shared_ptr<DssSlaveClientCommand>;

class DssSlaveClientImpl : public QObject, public DssSlaveClient {
    Q_OBJECT
public:
    struct Opts {
        QString binaryPath;
    };
    DssSlaveClientImpl(Opts&& opts);
    ~DssSlaveClientImpl();

    Promise<GetAgreeKeyResponse> getAgreeKey(const GetAgreeKeyRequest& request) override;

signals:
    void processStarted();
    void processErrorOccuredSignal();
    void processReady();

private slots:
    void processErrorOccured(QProcess::ProcessError error);
    void processFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void processReadyReadStandardError();
    void processReadyReadStandardOutput();

private:
    Q_DISABLE_COPY_MOVE(DssSlaveClientImpl);
    Promise<void> ensureProcessStarted();
    bool tryProcessNotification(const QJsonObject& obj);
    bool tryProcessCommandResponse(const QJsonObject& obj);
    void shutdownProcess();

    Promise<QJsonObject> sendCommand(const QString& commandName, const QJsonObject& request);

    Opts opts;
    std::unique_ptr<QProcess> process;
    std::mutex processMutex;
    std::mutex commandsMutex;
    std::vector<DssSlaveClientCommandPtr> commands;
};

}
}
}
