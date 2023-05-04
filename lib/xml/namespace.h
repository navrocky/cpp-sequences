#pragma once

#include "string.h"

typedef struct _xmlNs xmlNs;
typedef xmlNs* xmlNsPtr;

namespace XML {

class Namespace {
public:
    Namespace();
    Namespace(xmlNsPtr ns, bool owns);
    Namespace(Namespace&& other);
    ~Namespace();

    bool isNull() const { return ns == nullptr; }

    String getPrefix() const;
    String getHRef() const;

    xmlNsPtr getNs() const { return ns; }

private:
    Q_DISABLE_COPY(Namespace)

    xmlNsPtr ns;
    bool owns;
};

}
