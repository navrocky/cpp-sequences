#include "dss_slave_client.h"

#include <thread>

#include <QCryptographicHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrlQuery>

#include <lib/core/base64_tools.h>
#include <lib/core/context.h>
#include <lib/core/http_client_tools.h>
#include <lib/core/logger.h>
#include <lib/core/qvariant_walker.h>

using namespace std;
using namespace Core;

CLASS_LOGGER(Crypto::CryptoPro::Impl::DssSlaveClientImpl)

namespace Crypto {
namespace CryptoPro {
namespace Impl {

namespace {

QByteArray calcKeysHash(const ContextPtr& ctx, const QStringList& keys)
{
    auto sortedKeys = keys;
    std::sort(sortedKeys.begin(), sortedKeys.end());
    auto joinedKeys = sortedKeys.join(",").toUtf8();
    auto hash = QCryptographicHash::hash(joinedKeys, QCryptographicHash::Md5);
    qCDebug(log).noquote().nospace() << ctx << " <7236e6f6> Keys=" << keys.size() << " (" << joinedKeys
                                     << "), hash=" << hash.toBase64();
    return hash;
}

}

DssSlaveClientImpl::DssSlaveClientImpl(Opts&& opts)
    : opts(std::move(opts))
{
    Core::logInit(log, "<72e43c1d>",
        {
            LOG_VAR(this->opts.binaryPath),
        });
}

DssSlaveClientImpl::~DssSlaveClientImpl()
{
    if (process) {
        disconnect(process.get(), qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
            &DssSlaveClientImpl::processFinished);
        disconnect(process.get(), &QProcess::errorOccurred, this, &DssSlaveClientImpl::processErrorOccured);
        qCDebug(log) << "<f6fbb3e6> Terminate DSS slave service";
        shutdownProcess();
        process.reset();
    }
}

void DssSlaveClientImpl::processErrorOccured(QProcess::ProcessError error)
{
    qCCritical(log).noquote() << "<f1c8c70a> Process error occured: " << error;
    emit processErrorOccuredSignal("<a9998b1a> Process starting error occured");
}

void DssSlaveClientImpl::processFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    if (exitCode != 0) {
        qCCritical(log).noquote().nospace()
            << "<c83c5dd9> Process finished: exitCode=" << exitCode << ", exitStatus=" << exitStatus;
        emit processErrorOccuredSignal(QString("<69e0fadd> Process finished with erroneous status: %1").arg(exitCode));
    } else {
        qCDebug(log).noquote().nospace() << "<9c3f2709> Process finished: exitCode=" << exitCode
                                         << ", exitStatus=" << exitStatus;
    }
    unique_lock l(processMutex);
    process.reset();
}

void DssSlaveClientImpl::processReadyReadStandardError()
{
    process->setReadChannel(QProcess::ProcessChannel::StandardError);
    while (process->canReadLine()) {
        auto line = process->readLine();
        qCDebug(log).noquote() << "<59a46aa5> DSS slave stderr: " << line.trimmed();
    }
}

void DssSlaveClientImpl::processReadyReadStandardOutput()
{
    process->setReadChannel(QProcess::ProcessChannel::StandardOutput);
    while (process->canReadLine()) {
        auto line = process->readLine();
        qCDebug(log).noquote() << "<30cb8c33> DSS slave stdout: " << line;

        try {
            QJsonParseError parseError;
            auto jsonDoc = QJsonDocument::fromJson(line, &parseError);
            if (parseError.error != QJsonParseError::NoError) {
                throw InternalErrorException(QString("<3f2231bf> JSON parse error: %1").arg(parseError.errorString()));
            }
            if (jsonDoc.isObject()) {
                auto obj = jsonDoc.object();
                if (tryProcessNotification(obj))
                    continue;
                if (tryProcessCommandResponse(obj))
                    continue;
            }
            throw InternalErrorException(QString("<88899cd7> Unprocessed JSON: %1").arg(QString::fromUtf8(line)));
        } catch (const exception& e) {
            qCCritical(log).noquote() << "<990232e1> Process stdout error:" << Core::exceptionToString(e);
        }
    }
}

Promise<void> DssSlaveClientImpl::ensureProcessStarted()
{
    unique_lock l(processMutex);
    if (process)
        return QtPromise::resolve();

    if (opts.binaryPath.isEmpty())
        throw Core::InternalErrorException("<c2ac54fd> DSS slave binary path not defined");

    process = make_unique<QProcess>();

    QProcess* p = process.get();

    connect(p, &QProcess::started, this, &DssSlaveClientImpl::processStarted);
    connect(p, &QProcess::started, this, [] { qCDebug(log) << "<aa526ad0> Process started"; });
    Promise<void> startedPromise
        = QtPromise::connect(this, &DssSlaveClientImpl::processReady, &DssSlaveClientImpl::processErrorOccuredSignal);

    connect(process.get(), &QProcess::errorOccurred, this, &DssSlaveClientImpl::processErrorOccured);
    connect(process.get(), qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
        &DssSlaveClientImpl::processFinished);
    connect(process.get(), &QProcess::readyReadStandardError, this, &DssSlaveClientImpl::processReadyReadStandardError);
    connect(
        process.get(), &QProcess::readyReadStandardOutput, this, &DssSlaveClientImpl::processReadyReadStandardOutput);

    process->setProgram("/bin/bash");
    process->setArguments(QStringList() << "-c" << opts.binaryPath);
    if (!opts.logLevel.isEmpty()) {
        auto env = QProcessEnvironment::systemEnvironment();
        env.insert("DSS_SLAVE_LOG_LEVEL", opts.logLevel);
        process->setProcessEnvironment(env);
        auto sl = env.toStringList();
    }
    process->start();

    return startedPromise
        .timeout(opts.processReadyTimeoutInMsec,
            Core::TimeoutException(
                QString("<e3bf9de0> DSS slave start timeout %1 msec").arg(opts.processReadyTimeoutInMsec)))
        .fail([](const std::exception& e) {
            std::throw_with_nested(
                Core::InternalErrorException(QString("<d8d34356> Cannot start DSS slave process: %1").arg(e.what())));
        })
        .fail([](const QString& s) {
            throw Core::InternalErrorException(QString("<f7235bd2> Cannot start DSS slave process: %1").arg(s));
        });
}

bool DssSlaveClientImpl::tryProcessNotification(const QJsonObject& obj)
{
    auto it = obj.find("notification");
    if (it == obj.end())
        return false;
    auto type = it->toString();
    if (type == "serviceReady") {
        qCDebug(log).noquote() << "<45c2aca4> Service ready";
        emit processReady();
    } else {
        qCDebug(log).noquote() << "<537e5e55> Ingore unknown notification:" << type;
    }
    return true;
}

bool DssSlaveClientImpl::tryProcessCommandResponse(const QJsonObject& obj)
{
    auto it = obj.find("id");
    if (it == obj.end())
        return false;
    auto id = it->toString();
    auto commandIt = find_if(commands.begin(), commands.end(), [&](const auto& it) { return it->id == id; });
    if (commandIt == commands.end())
        throw InternalErrorException(QString("<9d0cc8fa> Command not found by id=%1").arg(id));
    auto command = *commandIt;
    command->finish(obj);
    commands.erase(commandIt);
    return true;
}

#include <signal.h>

void DssSlaveClientImpl::shutdownProcess()
{
    int timeout = 10000;
    int checkInterval = 100;
    process->closeReadChannel(QProcess::ProcessChannel::StandardOutput);
    process->closeReadChannel(QProcess::ProcessChannel::StandardError);
    process->closeWriteChannel();
    process->terminate();
    kill(process->processId(), SIGTERM);

    int cnt = 0;
    while (process->state() != QProcess::NotRunning) {
        this_thread::sleep_for(chrono::milliseconds(checkInterval));
        cnt++;
        if (cnt > timeout / checkInterval) {
            process->kill();
            qCWarning(log) << "<d9f42fc1> Kill DSS slave";
            return;
        }
    }
}

Promise<QJsonObject> DssSlaveClientImpl::sendCommand(
    const ContextPtr& ctx, const QString& commandName, const QJsonObject& request)
{
    return ensureProcessStarted().then([this, request, ctx] {
        auto id = QUuid::createUuid().toString(QUuid::Id128);
        QJsonObject o = request;
        o["id"] = id;
        o["command"] = "agreeKey";
        auto command = make_shared<DssSlaveClientCommand>(id);
        {
            unique_lock l(commandsMutex);
            commands.push_back(command);
        }

        Promise<void> commandFinishedPromise = QtPromise::connect(command.get(), &DssSlaveClientCommand::finished);

        QJsonDocument doc(o);
        auto commandJson = doc.toJson(QJsonDocument::Compact);
        process->write(commandJson + "\n");

        qCDebug(log).noquote() << ctx << "<f26b0219> Send command:" << commandJson;

        return commandFinishedPromise.then([command] {
            if (!command->errorMessage.isEmpty())
                throw InternalErrorException(QString("<09131b02> %1").arg(command->errorMessage));
            return command->response;
        });
    });
}

Promise<DssSlaveClient::GetAgreeKeyResponse> DssSlaveClientImpl::getAgreeKey(
    const ContextPtr& ctx, const GetAgreeKeyRequest& request)
{
    QJsonObject o;
    o["command"] = "agreeKey";
    o["ukm"] = QString(request.ukm.toBase64());
    o["publicKey"] = QString(request.publicKey.toBase64());
    o["storeKeysHash"] = QString(calcKeysHash(ctx, request.storeKeys).toBase64());
    o["key"] = request.fqcnKey;
    o["mask"] = QString(request.mask.toBase64());
    o["password"] = request.pin;

    return sendCommand(ctx, "agreeKey", o).then([](const QJsonObject& o) {
        return DssSlaveClient::GetAgreeKeyResponse {
            .agreeKey = o["agreeKey"].toString().toUtf8() >> Base64::decode(),
        };
    });
}

DssSlaveClientCommand::DssSlaveClientCommand(const QString& id)
    : id(id)
{
}

void DssSlaveClientCommand::finish(const QJsonObject& response)
{
    auto it = response.find("errorMessage");
    if (it != response.end()) {
        errorMessage = it->toString();
    } else {
        this->response = response;
    }
    emit finished();
}
}
}
}
