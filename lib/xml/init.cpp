#include "init.h"

#include <libxml/parser.h>

namespace XML {

void init()
{
    xmlInitParser();
}

void shutdown()
{
    xmlCleanupParser();
}

}
