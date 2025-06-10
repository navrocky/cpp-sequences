#pragma once

#include <utility>

template <typename T>
class Finalizator {
public:
    Finalizator(T&& block)
        : block(std::move(block))
    {
    }

    Finalizator(const Finalizator&) = delete;

    ~Finalizator() { block(); }

private:
    T block;
};

#define CONCAT_IMPL__(s1, s2) s1##s2
#define CONCAT__(s1, s2) CONCAT_IMPL__(s1, s2)

#define finalize Finalizator CONCAT__(finalize_block_, __COUNTER__) = [&]
