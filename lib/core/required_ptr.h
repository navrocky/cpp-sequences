#pragma once

#include <memory>

#include "exception.h"

template <typename T>
class RequiredPtr : public std::shared_ptr<T> {
public:
    RequiredPtr() = delete;

    template <class... Args>
    static RequiredPtr<T> create(Args&&... args)
    {
        return RequiredPtr<T>(std::make_shared<T>(std::forward<Args>(args)...));
    }

    template <typename Ptr>
    RequiredPtr(const Ptr& p)
        : std::shared_ptr<T>(checkForNull(p))
    {
    }

    void operator=(const std::shared_ptr<T>& p) { *this = checkForNull(p); }

private:
    const std::shared_ptr<T>& checkForNull(const std::shared_ptr<T>& p)
    {
        if (!p)
            throw Core::IllegalArgumentException("<16f846dd> Pointer is null");
        return p;
    }
};
