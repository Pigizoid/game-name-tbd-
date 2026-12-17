#pragma once

#include "types.h"

#include <random>

namespace Rogu {

class ContentRegistry;

class PetGridGenerator
{
public:
    explicit PetGridGenerator(const ContentRegistry& content);
    bool can_generate() const { return !triggers.empty() && !final_tile_outcomes.empty(); }
    PetGrid generate(std::mt19937& random) const;

private:
    std::vector<ResourceId> triggers;
    std::vector<ResourceId> outcomes;
    std::vector<ResourceId> final_tile_outcomes;
};

} // namespace Rogu
