#pragma once
#include "world/Types.hpp"
#include <memory>
#include <random>
#include <vector>

namespace pistachio {
class Pickup;
class Loot {
public:
    Loot(int minimum, int maximum) : minimum_(minimum), maximum_(maximum) {}
    std::vector<std::unique_ptr<Pickup>> drop(Vec origin, std::mt19937& random) const;
private:
    int minimum_, maximum_;
};
}
