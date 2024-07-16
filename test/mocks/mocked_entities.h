#pragma once

#include <lib/key_containers/key_containers.h>
#include <lib/key_containers/users_info.h>

namespace KC = KeyContainers;

KC::UserInfo mockUserInfo(const KC::UserInfo& ui = KC::UserInfo());
KC::NewKeyContainer mockKeyContainer(const KC::NewKeyContainer& kc = KC::NewKeyContainer());
KC::KeyContainerFile mockKeyContainerFile();

User mockUser(const User& user = User());
ContextPtr mockContext(const User& ui = User());
