#include "game_state.h"

#include "../content/content_registry.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <random>
#include <utility>

namespace Rogu {

namespace {

ResourceId random_resource(const std::vector<ResourceId>& pool, std::mt19937& random)
{
    return pool[std::uniform_int_distribution<std::size_t>(0, pool.size() - 1)(random)];
}

std::vector<ResourceId> roll_loot(const std::vector<ResourceId>& pool, int quantity,
                                  std::mt19937& random)
{
    std::vector<ResourceId> loot;
    loot.reserve(quantity);
    for (int i = 0; i < quantity; ++i) {
        loot.push_back(random_resource(pool, random));
    }
    return loot;
}

std::vector<ResourceId> roll_guaranteed_loot(const std::vector<ResourceId>& pool, int attempts,
                                             std::mt19937& random)
{
    std::vector<ResourceId> loot;
    loot.reserve(attempts);
    for (int i = 0; i < attempts; ++i) {
        const auto resource = random_resource(pool, random);
        const auto copies = std::count(loot.begin(), loot.end(), resource);
        // Each accepted copy halves this resource's chance on subsequent rolls.
        if (copies == 0 || std::bernoulli_distribution(std::ldexp(1.0, -static_cast<int>(copies)))(random)) {
            loot.push_back(resource);
        }
    }
    return loot;
}

PetGrid generate_enemy_grid(const std::vector<ResourceId>& triggers,
                            const std::vector<ResourceId>& outcomes,
                            const std::vector<ResourceId>& final_tile_outcomes,
                            std::mt19937& random)
{
    const auto count = std::uniform_int_distribution<std::size_t>(1, 4)(random);
    constexpr std::array<GridPosition, 4> directions{{{1, 0}, {-1, 0}, {0, 1}, {0, -1}}};
    std::vector<GridPosition> footprint{{0, 0}};
    while (footprint.size() < count) {
        std::vector<GridPosition> open;
        for (const auto cell : footprint) {
            for (const auto direction : directions) {
                const GridPosition next{cell.x + direction.x, cell.y + direction.y};
                if (std::find(footprint.begin(), footprint.end(), next) == footprint.end() &&
                    std::find(open.begin(), open.end(), next) == open.end()) {
                    open.push_back(next);
                }
            }
        }
        footprint.push_back(open[std::uniform_int_distribution<std::size_t>(0, open.size() - 1)(random)]);
    }

    const auto [left, right] = std::minmax_element(footprint.begin(), footprint.end(),
        [](GridPosition a, GridPosition b) { return a.x < b.x; });
    const auto [top, bottom] = std::minmax_element(footprint.begin(), footprint.end(),
        [](GridPosition a, GridPosition b) { return a.y < b.y; });
    const int width = right->x - left->x + 1;
    const int height = bottom->y - top->y + 1;
    PetGrid grid{width, height, std::vector<std::optional<Tile>>(width * height)};
    for (std::size_t index = 0; index < footprint.size(); ++index) {
        const auto position = footprint[index];
        Tile tile{static_cast<TileId>(index + 1)};
        tile.sockets[0] = random_resource(triggers, random);
        const bool has_right = std::find(footprint.begin(), footprint.end(),
                                         GridPosition{position.x + 1, position.y}) != footprint.end();
        const auto& tile_outcomes = has_right ? outcomes : final_tile_outcomes;
        const int outcome_count = std::uniform_int_distribution<int>(1, 3)(random);
        for (int i = 1; i <= outcome_count; ++i) {
            tile.sockets[i] = random_resource(tile_outcomes, random);
        }
        grid.at({position.x - left->x, position.y - top->y}) = tile;
    }
    return grid;
}

BattleOffer generate_battle_offer(const std::vector<ResourceId>& resource_ids,
                                  const std::vector<ResourceId>& triggers,
                                  const std::vector<ResourceId>& outcomes,
                                  const std::vector<ResourceId>& final_tile_outcomes,
                                  std::mt19937& random)
{
    std::uniform_int_distribution<int> party_size(1, 5);
    std::uniform_int_distribution<int> health(6, 14);
    std::uniform_int_distribution<int> attack(1, 4);
    std::uniform_int_distribution<int> defence(0, 3);
    std::uniform_int_distribution<int> triangle_count(10, 50);
    constexpr std::array names{"Slate", "Bristle", "Shard"};
    std::uniform_int_distribution<std::size_t> enemy_kind(0, names.size() - 1);
    // +0 through +5, with a mean of 1.42 additional resources.
    std::discrete_distribution<int> bonus_count{32, 27, 20, 12, 6, 3};

    BattleOffer offer;
    const int enemies = party_size(random);
    std::uniform_int_distribution<int> guaranteed_count(std::max(0, 4 - enemies),
                                                       std::clamp(9 - enemies, 0, 5));
    for (int i = 0; i < enemies; ++i) {
        const auto kind = enemy_kind(random);
        const int hp = health(random);
        offer.enemies.push_back({names[kind], {hp, hp, attack(random), defence(random)},
                                 static_cast<std::uint32_t>(random()), triangle_count(random),
                                 generate_enemy_grid(triggers, outcomes, final_tile_outcomes, random)});
    }
    const bool has_turn_start = std::any_of(offer.enemies.begin(), offer.enemies.end(),
        [](const BattleEnemy& enemy) {
            return std::any_of(enemy.grid.cells.begin(), enemy.grid.cells.end(), [](const auto& tile) {
                return tile && tile->sockets.front() == StarterResource::TurnStart;
            });
        });
    if (!has_turn_start && std::bernoulli_distribution(0.9)(random)) {
        auto& enemy = offer.enemies[std::uniform_int_distribution<int>(0, enemies - 1)(random)];
        auto& tiles = enemy.grid.cells;
        const auto count = std::count_if(tiles.begin(), tiles.end(), [](const auto& tile) { return tile.has_value(); });
        auto index = std::uniform_int_distribution<std::size_t>(0, count - 1)(random);
        for (auto& tile : tiles) {
            if (tile && index-- == 0) {
                tile->sockets.front() = StarterResource::TurnStart;
                break;
            }
        }
    }
    for (auto& enemy : offer.enemies) {
        enemy.guaranteed_loot = roll_guaranteed_loot(enemy.used_resources(), guaranteed_count(random), random);
        enemy.bonus_loot = roll_loot(resource_ids, bonus_count(random), random);
    }
    return offer;
}

} // namespace

std::vector<ResourceId> BattleEnemy::used_resources() const
{
    std::vector<ResourceId> resources;
    for (const auto& tile : grid.cells) {
        if (!tile) {
            continue;
        }
        for (auto socket : tile->sockets) {
            if (socket) {
                resources.push_back(*socket);
            }
        }
    }
    std::sort(resources.begin(), resources.end());
    resources.erase(std::unique(resources.begin(), resources.end()), resources.end());
    return resources;
}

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
    active_combat.reset();
    offered_battles.reset();
    chosen_battle.reset();
    offered_events.reset();
    chosen_event.reset();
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

const std::optional<std::array<BattleOffer, 3>>& GameState::battle_offers() const
{
    return offered_battles;
}

void GameState::prepare_battle_offers(const ContentRegistry& content)
{
    if (phase != GamePhase::Craft || offered_battles) {
        return;
    }
    const auto resource_ids = content.resource_ids();
    std::vector<ResourceId> triggers;
    std::vector<ResourceId> outcomes;
    std::vector<ResourceId> final_tile_outcomes;
    for (auto resource : resource_ids) {
        const auto* definition = content.find_resource(resource);
        assert(definition);
        if (definition->role == ResourceDefinition::Role::Trigger) {
            triggers.push_back(resource);
        } else {
            outcomes.push_back(resource);
            if (resource != StarterResource::RelayRight) {
                final_tile_outcomes.push_back(resource);
            }
        }
    }
    if (triggers.empty() || final_tile_outcomes.empty()) {
        return;
    }
    std::mt19937 random(std::random_device{}());
    offered_battles = std::array{
        generate_battle_offer(resource_ids, triggers, outcomes, final_tile_outcomes, random),
        generate_battle_offer(resource_ids, triggers, outcomes, final_tile_outcomes, random),
        generate_battle_offer(resource_ids, triggers, outcomes, final_tile_outcomes, random)};
}

bool GameState::choose_battle(std::size_t index)
{
    if (phase != GamePhase::Craft || !offered_battles || index >= offered_battles->size()) {
        return false;
    }
    chosen_battle = index;
    active_combat.emplace(player_pets, (*offered_battles)[index]);
    phase = GamePhase::Battle;
    return true;
}

const BattleOffer* GameState::current_battle() const
{
    return offered_battles && chosen_battle ? &(*offered_battles)[*chosen_battle] : nullptr;
}

void GameState::finish_battle(bool won)
{
    if (phase != GamePhase::Battle) {
        return;
    }
    if (won) {
        if (const auto* battle = current_battle()) {
            auto total = resources.size();
            for (const auto& enemy : battle->enemies) {
                total += enemy.guaranteed_loot.size() + enemy.bonus_loot.size();
            }
            resources.reserve(total);
            for (const auto& enemy : battle->enemies) {
                resources.insert(resources.end(), enemy.guaranteed_loot.begin(), enemy.guaranteed_loot.end());
                resources.insert(resources.end(), enemy.bonus_loot.begin(), enemy.bonus_loot.end());
            }
        }
        restore_pet_health();
    }
    phase = won ? GamePhase::Loot : GamePhase::Finished;
}

void GameState::prepare_event_offers(const ContentRegistry& content)
{
    if (phase != GamePhase::Loot || offered_events) {
        return;
    }

    auto candidates = content.events();
    EventOffers offers{};
    if (candidates.size() < offers.size()) {
        return;
    }

    constexpr int common_weight = 4;
    constexpr int rare_weight = 1;
    std::mt19937 random(std::random_device{}());
    for (auto& offer : offers) {
        std::vector<int> weights;
        weights.reserve(candidates.size());
        for (const auto& event : candidates) {
            weights.push_back(event.rare ? rare_weight : common_weight);
        }
        const auto index = std::discrete_distribution<std::size_t>(weights.begin(), weights.end())(random);
        offer = candidates[index].id;
        candidates.erase(candidates.begin() + index);
    }
    offered_events = offers;
}

bool GameState::choose_event(EventId id)
{
    if (phase != GamePhase::Loot || !offered_events ||
        std::find(offered_events->begin(), offered_events->end(), id) == offered_events->end()) {
        return false;
    }
    chosen_event = id;
    phase = GamePhase::Event;
    return true;
}

bool GameState::complete_event()
{
    if (phase != GamePhase::Event || !chosen_event) {
        return false;
    }
    phase = GamePhase::Well;
    return true;
}

void GameState::advance_area()
{
    if (phase == GamePhase::Well) {
        ++area;
        restore_pet_health();
        phase = GamePhase::Craft;
        offered_battles.reset();
        chosen_battle.reset();
        active_combat.reset();
        offered_events.reset();
        chosen_event.reset();
    }
}

void GameState::restore_pet_health()
{
    for (auto& pet : player_pets) {
        if (pet) {
            pet->stats.health = pet->stats.max_health;
        }
    }
    for (auto& pet : reserve_pets) {
        pet.stats.health = pet.stats.max_health;
    }
}

} // namespace Rogu
