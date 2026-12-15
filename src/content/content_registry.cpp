#include "content_registry.h"

#include <algorithm>
#include <utility>

namespace Rogu {

ContentRegistry::ContentRegistry()
{
    using Role = ResourceDefinition::Role;
    add_resource({StarterResource::TurnStart, "First Light", Role::Trigger,
                  "Activates this tile at the start of the turn."});
    add_resource({StarterResource::WhenHit, "Recoil", Role::Trigger,
                  "Activates this tile when this unit survives a hit, even if shield blocks it."});
    add_resource({StarterResource::Strike, "Strike", Role::Outcome,
                  "Deals this unit's attack damage to the opposing front unit."});
    add_resource({StarterResource::Guard, "Guard", Role::Outcome,
                  "Adds 1 shield. Disabled in Bloodlust.", 1, true});
    add_resource({StarterResource::Mend, "Mend", Role::Outcome,
                  "Restores 1 HP. Disabled in Bloodlust.", 1, true});
    add_resource({StarterResource::RelayRight, "Relay Right", Role::Outcome,
                  "Directly activates the tile to the right."});
}

void ContentRegistry::add_resource(ResourceDefinition definition)
{
    resources[definition.id] = std::move(definition);
}

const ResourceDefinition* ContentRegistry::find_resource(ResourceId id) const
{
    const auto found = resources.find(id);
    return found == resources.end() ? nullptr : &found->second;
}

std::vector<ResourceId> ContentRegistry::resource_ids() const
{
    std::vector<ResourceId> ids;
    ids.reserve(resources.size());
    for (const auto& entry : resources) {
        ids.push_back(entry.first);
    }
    std::sort(ids.begin(), ids.end());
    return ids;
}

const TrinketDefinition* ContentRegistry::find_trinket(TrinketId id) const
{
    static constexpr TrinketDefinition bell{"Brass Bell", "A trinket for testing equipment on a pet."};
    return id == BrassBell ? &bell : nullptr;
}

} // namespace Rogu
