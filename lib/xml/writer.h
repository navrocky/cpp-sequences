#pragma once

#include <functional>
#include <utility>
#include <vector>

#include <QTextStream>

namespace XML {

class Writer {
public:
    using Name = QString;
    using Value = QString;
    using Attr = std::pair<Name, Value>;
    using AttrSortFunc = std::function<bool(const Attr&, const Attr&)>;

    Writer(QTextStream& stream, const AttrSortFunc& attrSortFunc);

    void writeElementStart(const QString& prefix, const QString& nsUri, const QString& name);
    void closeStartElement(bool closed);
    void writeElementEnd();

    void writeAttribute(const QString& prefix, const QString& nsUri, const QString& name, const QString& value);

    void writeText(const QString& text);

    void writeCData(const QString& data);

private:
    void flushAttrs();
    QString getFullName(const QString& prefix, const QString& name);
    bool isNsRegistered(const QString& prefix, const QString& uri);
    void tryWriteNs(const QString& prefix, const QString& uri);

    struct Namespace {
        QString prefix;
        QString uri;
    };

    struct Element {
        QString fullName;
        std::vector<Namespace> namespaces;
    };

    QTextStream& stream;
    std::vector<Element> elementsStack;
    bool elementOpened;
    std::vector<Attr> attrs;
    AttrSortFunc attrSortFunc;
};

}
