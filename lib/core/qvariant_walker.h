#pragma once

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

    template <typename T>
    T optional(const T& defValue = T()) const;

    template <typename T, typename P>
    T optional(const P& defValueProvider) const;

    template <typename T>
    T required() const;

    // QString asString() const;
    // int32_t asInt32() const;
    // uint32_t asUInt32() const;
    QVariantList asList() const;
    QVariantMap asMap() const;

    template <typename Mapper, typename T = typename std::invoke_result<Mapper, const QVariantWalker&>::type>
    std::vector<T> mapList(const Mapper& mapper)
    {
        auto list = asList();
        std::vector<T> res;
        res.reserve(list.size());
        for (int i = 0; i < list.size(); i++) {
            res.push_back(mapper(QVariantWalker(list[i], joinPath(basePath, QString::number(i)))));
        }
        return res;
    }

    template <typename Mapper, typename T = typename std::invoke_result<Mapper, const QVariantWalker&>::type>
    T mapObj(const Mapper& mapper)
    {
        return mapper(*this);
    }

private:
    QString joinPath(const QString& left, const QString& right) const;

    QVariant v;
    QString basePath;
};

template <typename T, typename P>
inline T QVariantWalker::optional(const P& defValueProvider) const
{
    if (v.isNull() || !v.isValid())
        return defValueProvider();
    try {
        return qVariantAs<T>(v);
    } catch (const std::exception& e) {
        throw WalkError(e.what(), basePath);
    }
}

template <typename T>
inline T QVariantWalker::optional(const T& defValue) const
{
    return optional<T>([&]() { return defValue; });
}

template <typename T>
inline T QVariantWalker::required() const
{
    return optional<T>([&]() -> T { throw WalkError("<ffa3464e> Value expected", basePath); });
}

}
