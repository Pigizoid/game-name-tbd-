#include "battle_combat.h"

#include "game_state.h"
#include "../content/content_registry.h"

#include <algorithm>

namespace Rogu {

namespace {

constexpr int RoundEnergy = 100;

} // namespace

BattleCombat::BattleCombat(const std::vector<std::optional<PetState>>& players, const BattleOffer& offer)
    : first_enemy(players.size())
{
    units.reserve(players.size() + offer.enemies.size());
    for (const auto& pet : players) {
        units.push_back(pet ? Unit{pet->stats, pet->grid} : Unit{{0, 0, 0, 0}, {}});
    }
    for (const auto& enemy : offer.enemies) {
        units.push_back({enemy.stats, enemy.grid});
    }
    reset_round();
    check_result();
    if (!battle_result) {
        start_phase();
    }
}

void BattleCombat::reset_round()
{
    damage_this_round = false;
    for (auto& unit : units) {
        unit.activations_left = 0;
        for (auto& tile : unit.grid.cells) {
            if (tile) {
                tile->energy = RoundEnergy;
                unit.activations_left += 10 * RoundEnergy;
            }
        }
    }
}

void BattleCombat::start_phase()
{
    next_attacker = enemies_acting ? first_enemy : 0;
    const auto end = enemies_acting ? units.size() : first_enemy;
    for (std::size_t actor = next_attacker; actor < end; ++actor) {
        if (units[actor].stats.health > 0) {
            listen(actor, StarterResource::TurnStart);
        }
    }
}

BattleCombat::FormationPosition BattleCombat::position_of(std::size_t actor) const
{
    const bool enemy = enemy_actor(actor);
    return {enemy, enemy ? actor - first_enemy : actor};
}

std::optional<std::size_t> BattleCombat::living_unit_at(FormationPosition position) const
{
    const auto count = position.enemy ? units.size() - first_enemy : first_enemy;
    if (position.slot >= count) {
        return {};
    }
    const auto actor = position.enemy ? first_enemy + position.slot : position.slot;
    if (units[actor].stats.health <= 0) {
        return {};
    }
    return actor;
}

std::optional<BattleCombat::FormationPosition> BattleCombat::front(bool enemy) const
{
    const auto end = enemy ? units.size() : first_enemy;
    for (std::size_t actor = enemy ? first_enemy : 0; actor < end; ++actor) {
        if (units[actor].stats.health > 0) {
            return position_of(actor);
        }
    }
    return {};
}

void BattleCombat::check_result()
{
    if (!front(false)) {
        battle_result = BattleResult::Defeat;
    } else if (!front(true)) {
        battle_result = BattleResult::Victory;
    }
}

void BattleCombat::listen(std::size_t actor, ResourceId trigger)
{
    const auto& grid = units[actor].grid;
    for (int row = 0; row < grid.height; ++row) {
        for (int column = 0; column < grid.width; ++column) {
            const GridPosition cell{column, row};
            const auto& tile = grid.at(cell);
            if (tile && std::find(tile->sockets.begin(), tile->sockets.end(), trigger) != tile->sockets.end()) {
                activations.push({static_cast<PetId>(actor), cell, ActivationCause::Event});
            }
        }
    }
}

bool BattleCombat::hit_enemy(std::size_t actor, std::optional<FormationPosition> position, int damage)
{
    if (!position || position->enemy == enemy_actor(actor) || damage <= 0) {
        return false;
    }
    const auto target = living_unit_at(*position);
    if (!target) {
        return false;
    }

    damage_this_round = true;
    auto& stats = units[*target].stats;
    const int blocked = std::min(damage, std::max(0, stats.defence));
    stats.defence -= blocked;
    const int hp_loss = damage - blocked;
    stats.health = std::max(0, stats.health - hp_loss);
    if (hp_loss > 0 && stats.health > 0) {
        listen(*target, StarterResource::WhenHit);
    }
    return true;
}

void BattleCombat::heal_unit(FormationPosition position, int amount)
{
    const auto target = living_unit_at(position);
    if (target && amount > 0) {
        auto& stats = units[*target].stats;
        if (stats.health < stats.max_health) {
            stats.health += std::min(amount, stats.max_health - stats.health);
        }
    }
}

void BattleCombat::resolve_outcome(std::size_t actor, GridPosition cell, ResourceId resource, int amount)
{
    auto& unit = units[actor];
    switch (resource) {
    case StarterResource::Strike:
        hit_enemy(actor, front(!enemy_actor(actor)), unit.stats.attack);
        break;
    case StarterResource::Guard:
        unit.stats.defence += amount;
        break;
    case StarterResource::Mend:
        heal_unit(position_of(actor), amount);
        break;
    case StarterResource::RelayRight:
        ++cell.x;
        if (unit.grid.contains(cell) && unit.grid.at(cell)) {
            activations.push({static_cast<PetId>(actor), cell, ActivationCause::Chain});
        }
        break;
    }
}

bool BattleCombat::can_activate(const Activation& activation) const
{
    const auto& unit = units[activation.pet];
    const auto& tile = unit.grid.at(activation.tile);
    return unit.stats.health > 0 && tile && tile->energy > 0 && !tile->stunned &&
           unit.activations_left > 0;
}

const ResourceDefinition* BattleCombat::executable_outcome(std::optional<ResourceId> resource,
                                                            const ContentRegistry& content) const
{
    const auto* definition = resource ? content.find_resource(*resource) : nullptr;
    if (!definition || definition->role != ResourceDefinition::Role::Outcome ||
        (bloodlust() && definition->round_limited)) {
        return nullptr;
    }
    return definition;
}

std::vector<std::vector<ResourceId>> BattleCombat::pending_outcomes(const ContentRegistry& content) const
{
    std::vector<std::vector<ResourceId>> outcomes(units.size());
    if (battle_result) {
        return outcomes;
    }

    const auto append = [&](const Activation& activation, std::size_t start_socket) {
        const auto& tile = *units[activation.pet].grid.at(activation.tile);
        auto& chain = outcomes[activation.pet];
        for (std::size_t socket = start_socket; socket < tile.sockets.size(); ++socket) {
            if (const auto* definition = executable_outcome(tile.sockets[socket], content)) {
                chain.push_back(definition->id);
            }
        }
    };
    // An activation already in progress finishes even if its tile has spent its last energy.
    if (current_activation) {
        append(*current_activation, next_socket);
    }
    for (const auto& activation : activations.entries()) {
        if (can_activate(activation)) {
            append(activation, 0);
        }
    }
    return outcomes;
}

bool BattleCombat::next_outcome(const ContentRegistry& content)
{
    while (current_activation || !activations.empty()) {
        if (!current_activation) {
            const auto candidate = activations.pop();
            if (!can_activate(candidate)) {
                continue;
            }
            --units[candidate.pet].activations_left;
            current_activation = candidate;
            next_socket = 0;
        }

        const auto actor = current_activation->pet;
        const auto cell = current_activation->tile;
        auto& tile = *units[actor].grid.at(cell);
        while (next_socket < tile.sockets.size()) {
            const auto* definition = executable_outcome(tile.sockets[next_socket++], content);
            if (!definition) {
                continue;
            }
            --tile.energy;
            resolve_outcome(actor, cell, definition->id, definition->amount);
            const bool frenzy_hit = frenzy() && hit_enemy(actor, front(!enemy_actor(actor)), 1);
            action = BattleStep{actor, definition->id, frenzy_hit};
            return true;
        }
        current_activation.reset();
    }
    return false;
}

void BattleCombat::step(const ContentRegistry& content)
{
    if (battle_result) {
        return;
    }
    action.reset();

    if (next_outcome(content)) {
        check_result();
        return;
    }

    const auto end = enemies_acting ? units.size() : first_enemy;
    while (next_attacker < end) {
        const auto actor = next_attacker++;
        const auto& stats = units[actor].stats;
        if (stats.health > 0 && hit_enemy(actor, front(!enemy_actor(actor)), stats.attack)) {
            action = BattleStep{actor, std::nullopt};
            check_result();
            return;
        }
    }

    if (!enemies_acting) {
        enemies_acting = true;
    } else if (bloodlust() && !damage_this_round) {
        battle_result = BattleResult::Stalemate;
    } else {
        enemies_acting = false;
        ++round_number;
        reset_round();
    }
    if (!battle_result) {
        start_phase();
    }
}

} // namespace Rogu
