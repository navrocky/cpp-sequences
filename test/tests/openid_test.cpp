// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#include <lib/openid/jwt_token.h>

TEST_CASE("JWT token", "[openid]")
{
    auto testToken
        = "eyJhbGciOiJIUzUxMiIsInR5cCIgOiAiSldUIiwia2lkIiA6ICJjYTUzYzYzOS03YzEzLTQxODMtYjFkNS0zNTRlNzEwNGE3NzAifQ."
          "eyJleHAiOjE3MjU5Mzk1ODMsImlhdCI6MTcyNTkwMzU4MywianRpIjoiYjljMzk4MmMtZjEyOC00ZjU5LTg5NmEtMjM1ZTczMjFlYmNkIiwi"
          "aXNzIjoiaHR0cHM6Ly9kc3MuY3J5cHRvcHJvLnJ1Ojg0NDMvYXV0aC9yZWFsbXMvbWFzdGVyIiwic3ViIjoiOGZmYTY2NDgtM2U1Zi00ZjRj"
          "LTg1ZTctM2ZlYTczNjJkN2JjIiwidHlwIjoiU2VyaWFsaXplZC1JRCIsInNpZCI6ImYzZGQxMzlmLWFjMDctNGY5Ni1hODI2LTJhMWY1YTJm"
          "ZDQ1NCIsInN0YXRlX2NoZWNrZXIiOiJQdmhST1prQTVmSDlLY3lrYXRYV0lsZWdvSVFZck56UFdMZmI3YkVudEFFIn0."
          "BBl4vPY5i8BJfrXC4wX4ULNzlimp2KSYSGskAOD-TVyDV2MUloRxHRci0kFIeHt9OznUNVy7TPeZHb_3daqLxw";


    auto jwtToken = OpenId::JwtToken::fromString(testToken);
    REQUIRE(jwtToken.getSubject().toStdString() == "8ffa6648-3e5f-4f4c-85e7-3fea7362d7bc");
    REQUIRE(jwtToken.getIssuedAt().toString(Qt::ISODate).toStdString() == "2024-09-09T20:39:43");
    REQUIRE(jwtToken.getExpiresAt().toString(Qt::ISODate).toStdString() == "2024-09-10T06:39:43");
}
