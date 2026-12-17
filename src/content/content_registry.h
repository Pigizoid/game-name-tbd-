#pragma once

#include "../game/types.h"

#include <array>
#include <string>
#include <unordered_map>
#include <vector>

namespace Rogu {

struct ResourceDefinition
{
    ResourceId id = 0;
    std::string name;
    enum class Role { Trigger, Outcome };
    Role role = Role::Outcome;
    std::string description;
    int amount = 0;
    bool round_limited = false;
};

struct CharacterDefinition
{
    CharacterId id;
    const char* name;
};

enum class TrinketAppearance { Generic, TopHat };

struct TrinketDefinition
{
    TrinketId id;
    const char* name;
    const char* description;
    TrinketAppearance appearance = TrinketAppearance::Generic;
};

struct EventDefinition
{
    EventId id;
    const char* name;
    bool rare = false;
};

class ContentRegistry
{
public:
    ContentRegistry();
    void add_resource(ResourceDefinition definition);
    const ResourceDefinition* find_resource(ResourceId id) const;
    std::vector<ResourceId> resource_ids() const;
    const std::vector<TrinketDefinition>& trinkets() const;
    const TrinketDefinition* find_trinket(TrinketId id) const;
    const std::vector<EventDefinition>& events() const;
    const EventDefinition* find_event(EventId id) const;
    const std::array<CharacterDefinition, 3>& characters() const { return character_definitions; }

private:
    std::unordered_map<ResourceId, ResourceDefinition> resources;
    inline static constexpr std::array<CharacterDefinition, 3> character_definitions{{
        {CharacterId::Keeper, "Keeper"},
        {CharacterId::Tinker, "Tinker"},
        {CharacterId::Scout, "Scout"}
    }};
};

} // namespace Rogu
