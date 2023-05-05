#define CATCH_CONFIG_RUNNER

#include <QDir>

#include <lib/3rdparty/catch/catch.hpp>
#include <lib/core/finalize.h>
#include <lib/xml/init.h>

int main(int argc, char* argv[])
{
    XML::init();
    finalize { XML::shutdown(); };

    int result = Catch::Session().run(argc, argv);

    return result;
}
