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

const std::vector<TrinketDefinition>& ContentRegistry::trinkets() const
{
    static const std::vector<TrinketDefinition> definitions{
        {TopHat, "Top Hat", "A tall hat for testing equipment on a pet.", TrinketAppearance::TopHat}
    };
    return definitions;
}

const TrinketDefinition* ContentRegistry::find_trinket(TrinketId id) const
{
    const auto& definitions = trinkets();
    const auto found = std::find_if(definitions.begin(), definitions.end(), [id](const auto& trinket) {
        return trinket.id == id;
    });
    return found == definitions.end() ? nullptr : &*found;
}

const std::vector<EventDefinition>& ContentRegistry::events() const
{
    static const std::vector<EventDefinition> definitions{
        {EventId::Trader, "The Trader"},
        {EventId::ScrapHeap, "Scrap Heap"},
        {EventId::TollTroll, "Toll Troll"},
        {EventId::Storehouse, "Storehouse"},
        {EventId::Stones, "The Stones"},
        {EventId::Kennel, "Kennel", true},
        {EventId::Burrow, "Burrow"},
        {EventId::Den, "The Den"},
        {EventId::Trail, "The Trail"},
        {EventId::Rest, "The Rest"},
        {EventId::Workshop, "The Workshop", true},
        {EventId::Cabinet, "The Cabinet"},
        {EventId::Toymaker, "The Toymaker"},
        {EventId::Quarry, "Quarry", true},
        {EventId::Pawnshop, "The Pawnshop"},
        {EventId::Campsite, "Campsite"},
        {EventId::WatchTower, "Watch Tower"},
        {EventId::ArmsDealer, "Arms Dealer"},
        {EventId::WarBanner, "War Banner"},
        {EventId::Musket, "The Musket"},
        {EventId::Library, "The Library"},
        {EventId::RoundTable, "The Round Table"},
        {EventId::Anvil, "The Anvil", true},
        {EventId::Spare, "Spare", true},
        {EventId::Kiln, "The Kiln"},
        {EventId::ClockTower, "Clock Tower"},
        {EventId::Ritual, "Ritual"},
        {EventId::BigBucket, "Big Bucket"},
        {EventId::House, "The House"},
        {EventId::Book, "The Book"},
        {EventId::Salon, "Salon"},
        {EventId::Mines, "Mines", true},
        {EventId::Cemetery, "Cemetery"},
        {EventId::Shop, "Shop"},
        {EventId::PetShop, "Pet Shop"}
    };
    return definitions;
}

const EventDefinition* ContentRegistry::find_event(EventId id) const
{
    const auto& definitions = events();
    const auto found = std::find_if(definitions.begin(), definitions.end(), [id](const auto& event) {
        return event.id == id;
    });
    return found == definitions.end() ? nullptr : &*found;
}

} // namespace Rogu
