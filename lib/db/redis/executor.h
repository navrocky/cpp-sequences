#pragma once

#include <optional>
#include <vector>

#include <QString>
#include <QVariant>

#include <lib/core/definitions.h>
#include <lib/core/exception.h>

#include "definitions.h"

namespace DB {
namespace Redis {

class Reply {
public:
    enum class Status {
        VALUE,
        STATUS,
        ERROR,
    };

    Reply(void* reply);
    Reply(Status status, const QVariant& value);

    QVariant getValue() const;

    Status getStatus() const;
    bool hasError() const;

    Reply checkForError() const;

private:
    Status status;
    QVariant value;
};

QDebug& operator<<(QDebug& d, const Reply& r);

class Command {
public:
    Command(const char* tmpl, ...);
    ~Command();

    QString getCommandString() const;

    char* command = nullptr;
    int size = 0;
    std::optional<Reply> reply;
    QVariant meta;
};

template <typename... Args>
CommandPtr cmd(const char* tmpl, Args&&... args)
{
    return std::make_shared<Command>(tmpl, args...);
}

struct ExecOpts {
    bool useTransaction = true;
};

class Executor {
public:
    Executor(const Impl::ContextPtr& ctx);

    void execCommands(const ContextPtr& ctx, const std::vector<CommandPtr>& cmds, const ExecOpts& opts = ExecOpts());
    void execCommandsAndCheckForError(
        const ContextPtr& ctx, const std::vector<CommandPtr>& cmds, const ExecOpts& opts = ExecOpts());
    Reply execCommand(const ContextPtr& ctx, const CommandPtr& cmd, const ExecOpts& opts = ExecOpts());

    template <typename... Args>
    Reply execCommand(const ContextPtr& ctx, const char* tmpl, Args&&... args)
    {
        return execCommand(ctx, cmd(tmpl, args...));
    }

private:
    void execCommandsWithoutTransaction(const std::vector<CommandPtr>& cmds, const ExecOpts& opts = ExecOpts());
    void execCommandsWithTransaction(const std::vector<CommandPtr>& cmds, const ExecOpts& opts = ExecOpts());
    void appendCommands(const std::vector<CommandPtr>& cmds);
    void checkRedisResult(int res, const QString& message);

    Impl::ContextPtr ctx;
};

}
}
