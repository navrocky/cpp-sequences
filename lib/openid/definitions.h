#pragma once

#include <memory>

namespace OpenId {

class Client;
using ClientPtr = std::shared_ptr<Client>;

struct Configuration;
using ConfigurationPtr = std::shared_ptr<Configuration>;

struct Key;
using KeyPtr = std::shared_ptr<Key>;

class ConfigurationService;
using ConfigurationServicePtr = std::shared_ptr<ConfigurationService>;

class JwtToken;
using JwtTokenPtr = std::shared_ptr<JwtToken>;

}
