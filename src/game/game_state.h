#pragma once

#include "battle_combat.h"

#include <string>
#include <variant>
#include <vector>

namespace Rogu {

class ContentRegistry;

enum class GamePhase
{
    Boot,
    Craft,
    Event,
    Battle,
    Loot,
    Well,
    Finished
};

struct SocketAddress
{
    std::size_t pet;
    GridPosition cell;
    std::size_t socket;
};

// A loose resource uses its inventory index. Installed resources use a socket.
using ResourceLocation = std::variant<std::size_t, SocketAddress>;

struct ResourceDrop
{
    TileSockets sockets;
    std::optional<ResourceId> replaced;
};

struct PetLocation
{
    std::size_t index;
    bool in_reserve;
};

struct TrinketLocation
{
    std::size_t index;
    bool equipped;
};

struct BattleEnemy
{
    const char* name;
    CombatStats stats;
    std::uint32_t visual_seed;
    int triangle_count;
    PetGrid grid;
    std::vector<ResourceId> guaranteed_loot;
    std::vector<ResourceId> bonus_loot;

    std::vector<ResourceId> used_resources() const;
};

struct BattleOffer
{
    std::vector<BattleEnemy> enemies;
};

using EventOffers = std::array<EventId, 3>;

struct GameState
{
    GamePhase phase = GamePhase::Boot;
    int area = 0;
    CharacterId selected_character = CharacterId::Keeper;
    std::vector<std::optional<PetState>> player_pets;
    std::vector<PetState> reserve_pets;
    static constexpr std::size_t StartingTeamCapacity = 3;
    std::size_t team_capacity = StartingTeamCapacity;
    std::vector<ResourceId> resources;
    std::vector<TrinketId> trinkets;

    void start_new_run();
    static PetState make_starter_pet();
    std::optional<ResourceId> resource_at(const ResourceLocation& location) const;
    std::optional<ResourceDrop> preview_drop(const ResourceLocation& source, SocketAddress target) const;
    void drop_resource(const ResourceLocation& source, SocketAddress target);
    void return_resource(SocketAddress source);
    const PetState* pet_at(std::size_t slot) const;
    std::size_t active_pet_count() const;
    void place_pet(PetLocation source, std::size_t slot);
    void return_pet(std::size_t index);
    std::optional<TrinketId> trinket_at(TrinketLocation location) const;
    void equip_trinket(TrinketLocation source, std::size_t pet);
    void return_trinket(std::size_t pet);
    const std::optional<std::array<BattleOffer, 3>>& battle_offers() const;
    void prepare_battle_offers(const ContentRegistry& content);
    bool choose_battle(std::size_t index);
    const BattleOffer* current_battle() const;
    BattleCombat* combat() { return active_combat ? &*active_combat : nullptr; }
    const BattleCombat* combat() const { return active_combat ? &*active_combat : nullptr; }
    void finish_battle(bool won);
    const std::optional<EventOffers>& event_offers() const { return offered_events; }
    void prepare_event_offers(const ContentRegistry& content);
    bool choose_event(EventId id);
    std::optional<EventId> current_event() const { return chosen_event; }
    bool complete_event();
    void advance_area();

private:
    void restore_pet_health();
    std::optional<std::array<BattleOffer, 3>> offered_battles;
    std::optional<std::size_t> chosen_battle;
    std::optional<BattleCombat> active_combat;
    std::optional<EventOffers> offered_events;
    std::optional<EventId> chosen_event;
    void remove_trailing_team_gaps();
    const Tile* tile_at(SocketAddress address) const;
    Tile* tile_at(SocketAddress address);
};

} // namespace Rogu
