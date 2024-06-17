#pragma once

#include <lib/auth/permissions_service.h>

class MockedRolesRepository : public Auth::RolesRepository {
public:
    MockedRolesRepository(const std::vector<Auth::Role>& roles);

    std::vector<Auth::Role> findAll(const Auth::RolesFilter& filter) override;

    std::vector<Auth::Role> roles;
};
