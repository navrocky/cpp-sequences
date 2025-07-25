#pragma once

#include <optional>

#include <QVariant>

#include <lib/core/exception.h>

namespace Core {

class WalkError : public Core::IllegalArgumentException {
public:
    WalkError(const QString& message, const QString& path);
};

template <typename T>
T qVariantAs(const QVariant&);

class QVariantWalker {
public:
    QVariantWalker(const QVariant& v, const QString& basePath = QString());

    QVariantWalker walk(const QString& path) const;
    inline QVariantWalker operator[](const QString& path) const { return walk(path); }

    template <typename T = QVariant>
    std::optional<T> optional() const;

    template <typename T = QVariant>
    T optional(const T& defValue) const;

    template <typename T, typename P>
    T optionalOrProvide(const P& defValueProvider) const;

    template <typename T>
    T required() const;

    QVariantList asList() const;
    QVariantList asOptionalList() const;
    QVariantMap asMap() const;

    template <typename Mapper, typename T = typename std::invoke_result<Mapper, const QVariantWalker&>::type>
    std::vector<T> mapList(const Mapper& mapper)
    {
        return mapListImpl(asList(), mapper);
    }

    template <typename Mapper, typename T = typename std::invoke_result<Mapper, const QVariantWalker&>::type>
    std::vector<T> mapOptionalList(const Mapper& mapper)
    {
        return mapListImpl(asOptionalList(), mapper);
    }

    template <typename Mapper, typename T = typename std::invoke_result<Mapper, const QVariantWalker&>::type>
    T mapObj(const Mapper& mapper)
    {
        return mapper(*this);
    }

private:
    QString joinPath(const QString& left, const QString& right) const;

    template <typename Mapper, typename T = typename std::invoke_result<Mapper, const QVariantWalker&>::type>
    std::vector<T> mapListImpl(const QVariantList& list, const Mapper& mapper)
    {
        std::vector<T> res;
        res.reserve(list.size());
        for (int i = 0; i < list.size(); i++) {
            res.push_back(mapper(QVariantWalker(list[i], joinPath(basePath, QString::number(i)))));
        }
        return res;
    }

    QVariant v;
    QString basePath;
};

template <typename T>
inline std::optional<T> QVariantWalker::optional() const
{
    if (v.isNull() || !v.isValid())
        return std::nullopt;
    try {
        return qVariantAs<T>(v);
    } catch (const std::exception& e) {
        std::throw_with_nested(WalkError(e.what(), basePath));
    }
}

template <typename T, typename P>
inline T QVariantWalker::optionalOrProvide(const P& defValueProvider) const
{
    if (v.isNull() || !v.isValid())
        return defValueProvider();
    try {
        return qVariantAs<T>(v);
    } catch (const std::exception& e) {
        std::throw_with_nested(WalkError(e.what(), basePath));
    }
}

template <typename T>
inline T QVariantWalker::optional(const T& defValue) const
{
    return optionalOrProvide<T>([&]() { return defValue; });
}

template <typename T>
inline T QVariantWalker::required() const
{
    return optionalOrProvide<T>([&]() -> T { throw WalkError("<ffa3464e> Value expected", basePath); });
}

}
