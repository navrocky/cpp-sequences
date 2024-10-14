#pragma once

#include <optional>

#include <QVariant>

namespace Core {

template <typename T>
T variantAs(const QVariant&);

template <typename T>
struct AsMarker { };

template <typename T>
inline T operator>>(const QVariant& v, const AsMarker<T>& m)
{
    return Core::variantAs<T>(v);
}

template <typename T>
AsMarker<T> as()
{
    return AsMarker<T> {};
}

struct ToQVariantMarker { };
inline ToQVariantMarker toQVariant() { return {}; }

inline QVariant operator>>(const QString& s, const ToQVariantMarker&) { return s; }
inline QVariant operator>>(const int& i, const ToQVariantMarker&) { return i; }
inline QVariant operator>>(const QVariant& v, const ToQVariantMarker&) { return v; }

template <typename T>
QVariant operator>>(const std::optional<T>& opt, const ToQVariantMarker&)
{
    if (!opt)
        return QVariant();
    return *opt;
}

}
