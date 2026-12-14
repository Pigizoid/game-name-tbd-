#pragma once

#include "activation.h"

#include <string>
#include <variant>
#include <vector>

namespace Rogu {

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
    ActivationQueue activations;
    std::vector<std::string> combat_log;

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
    void begin_battle();
    void queue_activation(Activation activation);
    void resolve_pending_activations();

private:
    void remove_trailing_team_gaps();
    const Tile* tile_at(SocketAddress address) const;
    Tile* tile_at(SocketAddress address);
};

} // namespace Rogu
