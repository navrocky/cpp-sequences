#include "users_info.h"

namespace KeyContainers {

bool operator==(const UserInfo& u1, const UserInfo& u2)
{
    return u1.id == u2.id && u1.externalId == u2.externalId && u1.name == u2.name && u1.email == u2.email
        && u1.createdAt == u2.createdAt && u1.groups == u2.groups && u1.roles == u2.roles;
}

}
