#pragma once

#include <lib/key_containers/key_containers.h>
#include <lib/key_containers/users_info.h>

KeyContainers::UserInfo mockUserInfo(const KeyContainers::UserInfo& ui = KeyContainers::UserInfo());
KeyContainers::KeyContainer mockKeyContainer();
KeyContainers::KeyContainerFile mockKeyContainerFile();

User mockUser(const User& user = User());
ContextPtr mockContext(const User& ui = User());
