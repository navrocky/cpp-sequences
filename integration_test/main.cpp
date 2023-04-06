#define CATCH_CONFIG_RUNNER
#include <lib/3rdparty/catch/catch.hpp>

int main(int argc, char* argv[])
{
    int result = Catch::Session().run(argc, argv);
    return result;
}
