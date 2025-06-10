#include "executor.h"

#include <hiredis/hiredis.h>

#include <QLoggingCategory>
#include <QRegularExpression>

#include <lib/core/context.h>
#include <lib/core/finalize.h>
#include <lib/core/variant_tools.h>

#include "context.h"

using namespace Core;

namespace DB {
namespace Redis {

namespace {
Q_LOGGING_CATEGORY(log, "DB::Redis::Executor")
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// Reply

QVariant replyToQVariant(redisReply* r)
{
    switch (r->type) {
        case REDIS_REPLY_NIL:
            return QVariant();
        case REDIS_REPLY_INTEGER:
            return r->integer;
        case REDIS_REPLY_STATUS:
        case REDIS_REPLY_ERROR:
        case REDIS_REPLY_STRING:
            return QString::fromUtf8(r->str);
        case REDIS_REPLY_ARRAY: {
            QList<QVariant> elements;
            for (unsigned int i = 0; i < r->elements; i++) {
                elements.push_back(replyToQVariant(r->element[i]));
            }
            return elements;
        }
        default:
            throw Core::InternalErrorException(QString("<991437c9> Unsupported reply type: %1").arg(r->type));
    }
}

Reply::Reply(void* reply)
{
    auto r = (redisReply*)reply;

    finalize { freeReplyObject(reply); };

    switch (r->type) {
        case REDIS_REPLY_NIL:
        case REDIS_REPLY_INTEGER:
        case REDIS_REPLY_STRING:
        case REDIS_REPLY_ARRAY:
            status = Status::VALUE;
            break;
        case REDIS_REPLY_STATUS:
            status = Status::STATUS;
            break;
        case REDIS_REPLY_ERROR:
            status = Status::ERROR;
            break;
        default:
            throw Core::InternalErrorException(QString("<4631ebe8> Unsupported reply type: %1").arg(r->type));
    }

    value = replyToQVariant(r);
}

Reply::Reply(Status status, const QVariant& value)
    : status(status)
    , value(value)
{
}

QVariant Reply::getValue() const { return value; }

Reply::Status Reply::getStatus() const { return status; }

bool Reply::hasError() const { return getStatus() == Status::ERROR; }

Reply Reply::checkForError() const
{
    if (hasError())
        throw Core::InternalErrorException(
            QString("<79b6d7a6> Command execution error: %1").arg(getValue().toString()));
    return *this;
}

QString replyStatusToStr(Reply::Status status)
{
    switch (status) {
        case Reply::Status::VALUE:
            return "VALUE";
        case Reply::Status::STATUS:
            return "STATUS";
        case Reply::Status::ERROR:
            return "ERROR";
        default:
            throw Core::InternalErrorException("<2599013e>");
    }
}

QDebug& operator<<(QDebug& d, const Reply& r)
{
    d << "(status=" << replyStatusToStr(r.getStatus()) << ", value=" << r.getValue() << ")";
    return d;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// Command

Command::Command(const char* tmpl, ...)
{
    va_list args;
    va_start(args, tmpl);
    size = redisvFormatCommand(&command, tmpl, args);
    va_end(args);
    if (size < 0)
        throw Core::IllegalArgumentException("<10a04f37> Command formatting error");
}

Command::~Command()
{
    if (command)
#if HIREDIS_MAJOR >= 1
        hi_free(command);
#else
        free(command);
#endif
}

// Filter out special symbols in Redis command: *3\r\n$3\r\nSET\r\n$4\r\ntest\r\n$4\r\nTest\r\n
Q_GLOBAL_STATIC_WITH_ARGS(QRegularExpression, commandFilterRx, ("(\\*\\d+|\\r\\n|\\$\\d+)+"))

QString Command::getCommandString() const
{
    auto s = QString::fromStdString(command);
    s.replace(*commandFilterRx, " ");
    s = s.trimmed();
    return s;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// Executor

Executor::Executor(const Impl::ContextPtr& ctx)
    : ctx(ctx)
{
}

void Executor::execCommands(const ContextPtr& ctx, const std::vector<CommandPtr>& cmds, const ExecOpts& opts)
{
    if (cmds.empty())
        return;

    if (opts.useTransaction && cmds.size() > 1) {
        execCommandsWithTransaction(cmds, opts);
    } else {
        execCommandsWithoutTransaction(cmds, opts);
    }

    if (log().isDebugEnabled()) {
        for (const auto& cmd : cmds) {
            qCDebug(log).nospace() << ctx << " <5d80e9af> Command executed: " << cmd->getCommandString()
                                   << ", reply: " << cmd->reply.value();
        }
    }
}

void Executor::execCommandsAndCheckForError(
    const ContextPtr& ctx, const std::vector<CommandPtr>& cmds, const ExecOpts& opts)
{
    if (cmds.empty())
        return;
    execCommands(ctx, cmds, opts);
    for (const auto& c : cmds) {
        c->reply->checkForError();
    }
}

Reply Executor::execCommand(const ContextPtr& ctx, const CommandPtr& cmd, const ExecOpts& opts)
{
    execCommands(ctx, { cmd }, opts);
    if (!cmd->reply.has_value())
        throw Core::InternalErrorException("<49c70865>");
    return cmd->reply.value();
}

void Executor::execCommandsWithoutTransaction(const std::vector<CommandPtr>& cmds, const ExecOpts& opts)
{
    auto exec = [this](const std::vector<CommandPtr>& cmds) {
        std::vector<CommandPtr> cmdsToReexec;
        appendCommands(cmds);

        CommandPtr errCmd;
        int err = 0;
        QString errMsg;

        for (const auto& cmd : cmds) {
            void* reply;
            auto res = redisGetReply(ctx->ctx, &reply);
            if (res != REDIS_OK) {
                // код ошибки обрыва соединения
                if (ctx->ctx->err == 3) {
                    cmdsToReexec.push_back(cmd);
                } else {
                    errCmd = cmd;
                    err = ctx->ctx->err;
                    errMsg = QString::fromUtf8(ctx->ctx->errstr);
                }
            } else {
                cmd->reply = Reply(reply);
            }
        }

        if (errCmd) {
            throw Core::InternalErrorException(QString("<0618183c> Get reply error: %1 (%2), command: %3")
                    .arg(errMsg)
                    .arg(err)
                    .arg(errCmd->getCommandString()));
        }

        return cmdsToReexec;
    };

    auto cmdsToReexec = exec(cmds);

    if (!cmdsToReexec.empty()) {
        ctx->reconnect();
        auto cmdsToReexec = exec(cmds);
        if (!cmdsToReexec.empty()) {
            throw Core::InternalErrorException(QString("<07ae4281> Cannot execute commands after reconnection"));
        }
    }
}

void Executor::checkRedisResult(int res, const QString& message)
{
    if (res != REDIS_OK)
        throw Core::InternalErrorException(
            QString("%1: %2 (%3)").arg(message).arg(ctx->ctx->errstr).arg(ctx->ctx->err));
}

void Executor::execCommandsWithTransaction(const std::vector<CommandPtr>& cmds, const ExecOpts& opts)
{
    auto exec = [this, cmds] {
        auto setErrorToReplies = [&](const Reply& r) {
            for (const auto& cmd : cmds) {
                cmd->reply = Reply(r);
            }
        };

        auto res = redisAppendCommand(ctx->ctx, "MULTI");
        checkRedisResult(res, "<2d09c38b> Cannot append MULTI");

        appendCommands(cmds);

        res = redisAppendCommand(ctx->ctx, "EXEC");
        checkRedisResult(res, "<9feefe8c> Cannot append EXEC");

        // process MULTI reply
        void* reply;
        res = redisGetReply(ctx->ctx, &reply);
        if (res != REDIS_OK) {
            // Сигнализируем о получилении ошибки соединения
            if (ctx->ctx->err == 3)
                return false;
        }
        checkRedisResult(res, "<d22e7870> Get MULTI reply error");
        Reply multiReply(reply);
        if (multiReply.hasError()) {
            setErrorToReplies(multiReply);
            return true;
        }

        // skip commands reply
        for (unsigned int i = 0; i < cmds.size(); i++) {
            void* reply;
            res = redisGetReply(ctx->ctx, &reply);
            checkRedisResult(res, "<9590e02e> Get command reply error");
            Reply cmdReply(reply);
            if (cmdReply.hasError()) {
                setErrorToReplies(multiReply);
                return true;
            }
        }

        // get EXEC reply
        res = redisGetReply(ctx->ctx, &reply);
        checkRedisResult(res, "<b5a66b56> Get EXEC reply error");
        auto execReply = Reply(reply);
        if (execReply.hasError()) {
            setErrorToReplies(multiReply);
            return true;
        }

        auto replies = execReply.getValue() >> as<QVariantList>();

        for (int i = 0; i < replies.size(); i++) {
            cmds[i]->reply = Reply(Reply::Status::VALUE, replies[i]);
        }
        return true;
    };

    if (!exec()) {
        // при получении ошибки соединения пытаемся переподключиться и выполнить команды ещё раз
        ctx->reconnect();
        if (!exec()) {
            throw Core::InternalErrorException(QString("<8a3010db> Cannot execute commands after reconnection"));
        }
    }
}

void Executor::appendCommands(const std::vector<CommandPtr>& cmds)
{
    for (const auto& cmd : cmds) {
        cmd->reply = std::nullopt;
        auto res = redisAppendFormattedCommand(ctx->ctx, cmd->command, cmd->size);
        if (res != REDIS_OK)
            throw Core::InternalErrorException(QString("<bbab149b> Append command error: %1, command: %2")
                    .arg(ctx->ctx->errstr, cmd->getCommandString()));
    }
}
}
}
