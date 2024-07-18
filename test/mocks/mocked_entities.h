#pragma once

#include <lib/key_containers/key_containers.h>
#include <lib/key_containers/users_info.h>

namespace KC = KeyContainers;

Id mockId();
KC::UserInfo mockUserInfo(const KC::UserInfo& ui = KC::UserInfo());
KC::NewKeyContainer mockNewKeyContainer(const KC::NewKeyContainer& kc = KC::NewKeyContainer());
KC::KeyContainer mockKeyContainer(const KC::KeyContainer& kc = KC::KeyContainer());
KC::KeyContainerFile mockKeyContainerFile();

User mockUser(const User& user = User());
ContextPtr mockContext(const User& ui = User());
