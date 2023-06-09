#include "remove_formatting_transform.h"

#include <lib/core/exception.h>
#include <lib/core/finalize.h>

#include "simple_parser.h"
#include "writer.h"

namespace XML {

QByteArray RemoveFormattingTransform::transform(const TransformInput& input) const
{
    QByteArray content;
    QTextStream s(&content, QIODevice::WriteOnly);
    Writer writer(s, nullptr);

    SimpleParser parser(QString::fromUtf8(input.transformed));
    parser.onElem = [&writer](const ParsedElement& el) {
        writer.writeElementStart(QString(), QString(), el.name);
        for (const ParsedAttr& attr : el.attrs) {
            writer.writeAttribute(QString(), QString(), attr.name, attr.value);
        }
        writer.closeStartElement(el.closed);
    };
    parser.onElemEnd = [&writer](const ParsedElementEnd& elEnd) { writer.writeElementEnd(); };
    parser.onContent = [&writer](const QString& content) {
        if (!content.trimmed().isEmpty())
            writer.writeText(content);
    };
    parser.onCData = [&writer](const QString& content) { writer.writeCData(content); };
    parser.parse();

    s.flush();
    return content;
}

}
