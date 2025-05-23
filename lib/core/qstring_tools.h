#pragma once

#include <QString>
#include <QVariant>

struct ToQStringMarker { };
inline ToQStringMarker toQString() { return {}; }

inline QString operator>>(const QString& s, const ToQStringMarker&) { return s; }

QString operator>>(const QVariant& s, const ToQStringMarker&);

template <typename K, typename V>
QString operator>>(const QMap<K, V>& m, const ToQStringMarker&)
{
    QString res = "{";
    QStringList sl;
    for (const K& key : m.keys()) {
        sl << QString("%1=%2").arg(key >> toQString(), m[key] >> toQString());
    }
    return res + sl.join(",") + "}";
}
template <typename T>
QString operator>>(const QList<T>& v, const ToQStringMarker&)
{
    QString res = "[";
    QStringList sl;
    for (const T& it : v) {
        sl << (it >> toQString());
    }
    return res + sl.join(",") + "]";
}

struct ToBoolMarker { };
inline ToBoolMarker toBool() { return {}; }
bool operator>>(const QString& s, const ToBoolMarker&);

struct ToIntMarker { };
inline ToIntMarker toInt() { return {}; }
bool operator>>(const QString& s, const ToIntMarker&);
