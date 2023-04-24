#pragma once

#include <QByteArray>
#include <QString>

QString getResourceFilePath(const QString& name);
QByteArray readResource(const QString& name);

void writeFile(const QString& name, const QByteArray& data);

class ToStdStringMarker { };

inline ToStdStringMarker toStdString() { return ToStdStringMarker(); }

inline std::string operator>>(const QByteArray& ba, const ToStdStringMarker& marker)
{
    return std::string(ba.data(), ba.size());
}
