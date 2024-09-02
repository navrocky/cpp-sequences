#pragma once

#include <map>
#include <optional>

#include <QString>

namespace Core {

class CommandLineOptions {
public:
    // parse key=value string and add this option value
    void parseAndAdd(const QString&);

    std::optional<QString> tryGet(const QString& key) const;

private:
    std::map<QString, QString> keyValues;
};

}
