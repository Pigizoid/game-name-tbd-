#pragma once

#include "../game/types.h"

#include <string>
#include <unordered_map>

namespace Rogu {

struct ResourceDefinition
{
    ResourceId id = 0;
    std::string name;
};

class ContentRegistry
{
public:
    void add_resource(ResourceDefinition definition);
    const ResourceDefinition* find_resource(ResourceId id) const;

private:
    std::unordered_map<ResourceId, ResourceDefinition> resources;
};

} // namespace Rogu
