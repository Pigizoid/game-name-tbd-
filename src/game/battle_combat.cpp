#include "battle_combat.h"

#include "game_state.h"
#include "../content/content_registry.h"

#include <algorithm>

namespace Rogu {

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
                tile->energy = Tile::EnergyPerRound;
                unit.activations_left += 10 * Tile::EnergyPerRound;
            }
        }
    }
}

void BattleCombat::start_phase()
{
    next_phase_actor = enemies_acting ? first_enemy : 0;
    queue_next_phase_actor();
}

bool BattleCombat::queue_next_phase_actor()
{
    const auto end = enemies_acting ? units.size() : first_enemy;
    while (next_phase_actor < end) {
        const auto actor = next_phase_actor++;
        if (units[actor].stats.health > 0) {
            listen(actor, StarterResource::TurnStart);
            if (!activations.empty()) {
                return true;
            }
        }
    }
    return false;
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

std::optional<std::size_t> BattleCombat::front_slot(bool enemy) const
{
    const auto position = front(enemy);
    return position ? std::optional<std::size_t>{position->slot} : std::nullopt;
}

void BattleCombat::listen(std::size_t actor, ResourceId trigger)
{
    const auto& grid = units[actor].grid;
    for (int row = 0; row < grid.height; ++row) {
        for (int column = 0; column < grid.width; ++column) {
            const GridPosition cell{column, row};
            const auto& tile = grid.at(cell);
            if (!tile) {
                continue;
            }
            for (std::size_t socket = 0; socket < tile->sockets.size(); ++socket) {
                if (tile->sockets[socket] == trigger) {
                    activations.push({static_cast<PetId>(actor), cell, ActivationCause::Event, trigger, socket});
                }
            }
        }
    }
}

bool BattleCombat::hit_enemy(std::size_t actor, std::optional<FormationPosition> position, int damage,
                             BattleImpactKind kind)
{
    if (!position || position->enemy == enemy_actor(actor) || damage <= 0) {
        return false;
    }
    const auto target = living_unit_at(*position);
    if (!target) {
        return false;
    }

    impact = BattleImpact{actor, *target, kind, damage};
    return true;
}

BattleInaction BattleCombat::heal_unit(std::size_t actor, FormationPosition position, int amount)
{
    const auto target = living_unit_at(position);
    if (!target) {
        return BattleInaction::NoTarget;
    }
    const auto& stats = units[*target].stats;
    if (stats.health >= stats.max_health) {
        return BattleInaction::FullHealth;
    }
    if (amount <= 0) {
        return BattleInaction::NoEffect;
    }
    impact = BattleImpact{actor, *target, BattleImpactKind::Healing,
                          std::min(amount, stats.max_health - stats.health)};
    return BattleInaction::None;
}

void BattleCombat::queue_frenzy_hit()
{
    if (frenzy() && action && !action->trigger) {
        const auto actor = action->actor;
        action->frenzy_hit = hit_enemy(actor, front(!enemy_actor(actor)), 1, BattleImpactKind::Frenzy);
    }
}

void BattleCombat::land_impact()
{
    const auto landed = *impact;
    impact.reset();
    auto& stats = units[landed.target].stats;
    switch (landed.kind) {
    case BattleImpactKind::Damage:
    case BattleImpactKind::Frenzy: {
        damage_this_round = true;
        const int blocked = std::min(landed.amount, std::max(0, stats.defence));
        stats.defence -= blocked;
        const int hp_loss = landed.amount - blocked;
        stats.health = std::max(0, stats.health - hp_loss);
        if (stats.health > 0) {
            listen(landed.target, StarterResource::WhenHit);
        }
        break;
    }
    case BattleImpactKind::Healing:
        stats.health += landed.amount;
        break;
    case BattleImpactKind::Shield:
        stats.defence += landed.amount;
        break;
    }
    if (landed.kind != BattleImpactKind::Frenzy) {
        queue_frenzy_hit();
    }
    if (!impact) {
        check_result();
    }
}

BattleInaction BattleCombat::resolve_outcome(std::size_t actor, GridPosition cell,
                                             const ResourceDefinition& resource,
                                             const ContentRegistry& content)
{
    const auto& unit = units[actor];
    switch (resource.id) {
    case StarterResource::Strike:
        if (unit.stats.attack <= 0) {
            return BattleInaction::ZeroAttack;
        }
        return hit_enemy(actor, front(!enemy_actor(actor)), unit.stats.attack)
                   ? BattleInaction::None : BattleInaction::NoTarget;
    case StarterResource::Guard:
        if (resource.amount <= 0) {
            return BattleInaction::NoEffect;
        }
        impact = BattleImpact{actor, actor, BattleImpactKind::Shield, resource.amount};
        return BattleInaction::None;
    case StarterResource::Mend:
        return heal_unit(actor, position_of(actor), resource.amount);
    case StarterResource::RelayRight: {
        ++cell.x;
        if (!unit.grid.contains(cell) || !unit.grid.at(cell)) {
            return BattleInaction::NoLinkedTile;
        }
        const Activation linked{static_cast<PetId>(actor), cell, ActivationCause::Chain, std::nullopt};
        if (!can_activate(linked)) {
            return BattleInaction::LinkedTileUnavailable;
        }
        const auto& sockets = unit.grid.at(cell)->sockets;
        if (std::none_of(sockets.begin(), sockets.end(), [&](auto socket) {
                return executable_outcome(socket, content) != nullptr;
            })) {
            return BattleInaction::NoLinkedOutcomes;
        }
        activations.push(linked);
        return BattleInaction::None;
    }
    }
    return BattleInaction::NoEffect;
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

std::vector<std::vector<ResourceId>> BattleCombat::pending_chain(const ContentRegistry& content) const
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
        if (!can_activate(activation)) {
            continue;
        }
        if (activation.trigger) {
            outcomes[activation.pet].push_back(*activation.trigger);
        } else {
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
            if (candidate.trigger) {
                action = BattleStep{candidate.pet, *candidate.trigger, candidate.tile, candidate.trigger_socket, true};
                return true;
            }
        }

        const auto actor = current_activation->pet;
        const auto cell = current_activation->tile;
        auto& tile = *units[actor].grid.at(cell);
        while (next_socket < tile.sockets.size()) {
            const auto socket = next_socket++;
            const auto* definition = executable_outcome(tile.sockets[socket], content);
            if (!definition) {
                continue;
            }
            --tile.energy;
            action = BattleStep{actor, definition->id, cell, socket};
            action->inaction = resolve_outcome(actor, cell, *definition, content);
            if (!impact) {
                queue_frenzy_hit();
            }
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
    if (impact) {
        land_impact();
        return;
    }
    action.reset();

    if (next_outcome(content)) {
        return;
    }

    // Reactions use the same activation queue and leave the phase's turn order intact.
    if (queue_next_phase_actor()) {
        return;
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
