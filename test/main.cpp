#define CATCH_CONFIG_RUNNER
#include "catch.hpp"

#include <QDir>

#include <lib/core/finalize.h>
#include <lib/xml/init.h>

int main(int argc, char* argv[])
{
    XML::init();
    finalize { XML::shutdown(); };

    Q_INIT_RESOURCE(resources);
    finalize { Q_CLEANUP_RESOURCE(resources); };

    int result = Catch::Session().run(argc, argv);

    return result;
}
