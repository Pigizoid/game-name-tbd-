#include "content_registry.h"

#include <utility>

namespace Rogu {

void ContentRegistry::add_resource(ResourceDefinition definition)
{
    resources[definition.id] = std::move(definition);
}

const ResourceDefinition* ContentRegistry::find_resource(ResourceId id) const
{
    const auto found = resources.find(id);
    return found == resources.end() ? nullptr : &found->second;
}

} // namespace Rogu
