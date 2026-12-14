#include "game_state.h"

#include <algorithm>
#include <cstdlib>
#include <utility>

namespace Rogu {

PetState GameState::make_starter_pet()
{
    return {1, {10, 10, 2, 1},
            {2, 2, {Tile{1, {StarterResource::TurnStart, StarterResource::Strike,
                             std::nullopt, StarterResource::RelayRight}},
                    Tile{2, {StarterResource::WhenHit, StarterResource::Guard,
                             StarterResource::Mend, StarterResource::Strike}},
                    Tile{3}, Tile{4}}}};
}

void GameState::start_new_run()
{
    phase = GamePhase::Craft;
    area = 1;
    player_pets = {make_starter_pet()};
    reserve_pets.clear();
    team_capacity = StartingTeamCapacity;
    resources = {StarterResource::TurnStart, StarterResource::WhenHit, StarterResource::Strike,
                 StarterResource::Guard, StarterResource::Mend, StarterResource::RelayRight};
    trinkets = {BrassBell};
    activations.clear();
    combat_log.clear();
}

const Tile* GameState::tile_at(SocketAddress address) const
{
    const auto* pet = pet_at(address.pet);
    if (!pet || address.socket >= TileSockets{}.size()) {
        return nullptr;
    }
    const PetGrid& grid = pet->grid;
    if (!grid.contains(address.cell)) {
        return nullptr;
    }
    const auto& cell = grid.at(address.cell);
    return cell ? &*cell : nullptr;
}

Tile* GameState::tile_at(SocketAddress address)
{
    return const_cast<Tile*>(std::as_const(*this).tile_at(address));
}

std::optional<ResourceId> GameState::resource_at(const ResourceLocation& location) const
{
    if (const auto* index = std::get_if<std::size_t>(&location)) {
        return *index < resources.size() ? std::optional<ResourceId>{resources[*index]} : std::nullopt;
    }
    const auto address = std::get<SocketAddress>(location);
    const auto* tile = tile_at(address);
    return tile ? tile->sockets[address.socket] : std::nullopt;
}

std::optional<ResourceDrop> GameState::preview_drop(const ResourceLocation& source, SocketAddress target) const
{
    const auto resource = resource_at(source);
    const Tile* tile = tile_at(target);
    if (!resource || !tile) {
        return std::nullopt;
    }
    ResourceDrop drop{tile->sockets, std::nullopt};
    const auto* origin = std::get_if<SocketAddress>(&source);
    if (origin && tile_at(*origin) == tile) {
        drop.sockets[origin->socket].reset();
    }

    const int destination = static_cast<int>(target.socket);
    int empty = -1;
    for (int index = 0; index < static_cast<int>(drop.sockets.size()); ++index) {
        if (!drop.sockets[index] &&
            (empty < 0 || std::abs(index - destination) < std::abs(empty - destination))) {
            empty = index;
        }
    }
    if (empty < 0) {
        drop.replaced = drop.sockets[destination];
    } else {
        while (empty != destination) {
            const int neighbor = empty < destination ? empty + 1 : empty - 1;
            drop.sockets[empty] = drop.sockets[neighbor];
            empty = neighbor;
        }
    }
    drop.sockets[destination] = resource;
    return drop;
}

void GameState::drop_resource(const ResourceLocation& source, SocketAddress target)
{
    const auto drop = preview_drop(source, target);
    if (!drop) {
        return;
    }
    if (drop->replaced) {
        resources.push_back(*drop->replaced);
    }
    if (const auto* index = std::get_if<std::size_t>(&source)) {
        resources.erase(resources.begin() + *index);
    } else {
        const auto origin = std::get<SocketAddress>(source);
        tile_at(origin)->sockets[origin.socket].reset();
    }
    tile_at(target)->sockets = drop->sockets;
}

void GameState::return_resource(SocketAddress source)
{
    if (const auto resource = resource_at(source)) {
        resources.push_back(*resource);
        tile_at(source)->sockets[source.socket].reset();
    }
}

const PetState* GameState::pet_at(std::size_t slot) const
{
    return slot < player_pets.size() && player_pets[slot] ? &*player_pets[slot] : nullptr;
}

std::size_t GameState::active_pet_count() const
{
    return std::count_if(player_pets.begin(), player_pets.end(),
                         [](const auto& pet) { return pet.has_value(); });
}

void GameState::remove_trailing_team_gaps()
{
    while (!player_pets.empty() && !player_pets.back()) {
        player_pets.pop_back();
    }
}

void GameState::place_pet(PetLocation source, std::size_t slot)
{
    const auto slots = std::max(player_pets.size(), team_capacity);
    if (slot >= slots) {
        return;
    }
    if (source.in_reserve) {
        if (source.index >= reserve_pets.size()) {
            return;
        }
        if (active_pet_count() >= team_capacity) {
            if (pet_at(slot)) {
                std::swap(*player_pets[slot], reserve_pets[source.index]);
            }
            return;
        }

        auto gap = slot;
        while (gap < slots && pet_at(gap)) {
            ++gap;
        }
        if (gap == slots) {
            gap = slot;
            while (pet_at(gap)) {
                --gap;
            }
        }
        player_pets.resize(std::max(player_pets.size(), std::max(gap, slot) + 1));
        while (gap != slot) {
            const auto neighbor = gap < slot ? gap + 1 : gap - 1;
            player_pets[gap] = std::move(player_pets[neighbor]);
            gap = neighbor;
        }
        player_pets[slot] = std::move(reserve_pets[source.index]);
        reserve_pets.erase(reserve_pets.begin() + source.index);
        return;
    }
    if (!pet_at(source.index) || source.index == slot) {
        return;
    }
    if (!pet_at(slot)) {
        player_pets.resize(std::max(player_pets.size(), slot + 1));
        std::swap(player_pets[source.index], player_pets[slot]);
        remove_trailing_team_gaps();
        return;
    }
    // Reorder the occupied slots while keeping gaps open.
    const bool forward = source.index < slot;
    auto previous = source.index;
    for (auto next = source.index; next != slot;) {
        next = forward ? next + 1 : next - 1;
        if (pet_at(next)) {
            std::swap(player_pets[previous], player_pets[next]);
            previous = next;
        }
    }
}

void GameState::return_pet(std::size_t index)
{
    if (pet_at(index)) {
        reserve_pets.push_back(std::move(*player_pets[index]));
        player_pets[index].reset();
        remove_trailing_team_gaps();
    }
}

std::optional<TrinketId> GameState::trinket_at(TrinketLocation location) const
{
    if (location.equipped) {
        const auto* pet = pet_at(location.index);
        return pet ? pet->trinket : std::nullopt;
    }
    return location.index < trinkets.size() ? std::optional<TrinketId>{trinkets[location.index]} : std::nullopt;
}

void GameState::equip_trinket(TrinketLocation source, std::size_t pet)
{
    const auto trinket = trinket_at(source);
    if (!trinket || !pet_at(pet) || (source.equipped && source.index == pet)) {
        return;
    }
    auto& target = player_pets[pet]->trinket;
    if (target) {
        trinkets.push_back(*target);
    }
    if (source.equipped) {
        player_pets[source.index]->trinket.reset();
    } else {
        trinkets.erase(trinkets.begin() + source.index);
    }
    target = trinket;
}

void GameState::return_trinket(std::size_t pet)
{
    if (const auto trinket = trinket_at({pet, true})) {
        trinkets.push_back(*trinket);
        player_pets[pet]->trinket.reset();
    }
}

void GameState::begin_battle()
{
    phase = GamePhase::Battle;
    activations.clear();
    combat_log.push_back("Battle started");
}

void GameState::queue_activation(Activation activation)
{
    activations.push(activation);
}

void GameState::resolve_pending_activations()
{
    while (!activations.empty())
    {
        const Activation activation = activations.pop();
        combat_log.push_back("Tile activation resolved");

        // Outcome resolution will be added here once the first resource
        // catalogue exists. Keeping the queue boundary explicit lets us test
        // ordering before adding the full combat rules.
        (void)activation;
    }
}

} // namespace Rogu
