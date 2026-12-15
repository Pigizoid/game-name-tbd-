#pragma once

#include "activation.h"

namespace Rogu {

struct BattleOffer;
struct ResourceDefinition;
class ContentRegistry;

enum class BattleResult { Victory, Defeat, Stalemate };

struct BattleStep
{
    std::size_t actor;
    std::optional<ResourceId> outcome;
    bool frenzy_hit = false;
};

class BattleCombat
{
public:
    static constexpr int FrenzyRound = 10;
    static constexpr int BloodlustRound = 15;

    BattleCombat(const std::vector<std::optional<PetState>>& players, const BattleOffer& offer);

    int round() const { return round_number; }
    bool frenzy() const { return round_number >= FrenzyRound; }
    bool bloodlust() const { return round_number >= BloodlustRound; }
    bool enemy_phase() const { return enemies_acting; }
    std::optional<BattleResult> result() const { return battle_result; }
    const CombatStats& player_stats(std::size_t slot) const { return units[slot].stats; }
    const CombatStats& enemy_stats(std::size_t slot) const { return units[enemy_actor_index(slot)].stats; }
    std::size_t enemy_actor_index(std::size_t slot) const { return first_enemy + slot; }
    bool enemy_actor(std::size_t actor) const { return actor >= first_enemy; }
    void step(const ContentRegistry& content);
    const std::optional<BattleStep>& last_action() const { return action; }
    std::vector<std::vector<ResourceId>> pending_outcomes(const ContentRegistry& content) const;

private:
    struct Unit
    {
        CombatStats stats;
        PetGrid grid;
        std::size_t activations_left = 0;
    };

    struct FormationPosition
    {
        bool enemy;
        std::size_t slot;
    };

    void reset_round();
    void start_phase();
    void listen(std::size_t actor, ResourceId trigger);
    bool can_activate(const Activation& activation) const;
    const ResourceDefinition* executable_outcome(std::optional<ResourceId> resource,
                                                  const ContentRegistry& content) const;
    bool next_outcome(const ContentRegistry& content);
    void resolve_outcome(std::size_t actor, GridPosition cell, ResourceId resource, int amount);
    bool hit_enemy(std::size_t actor, std::optional<FormationPosition> position, int damage);
    void heal_unit(FormationPosition position, int amount);
    FormationPosition position_of(std::size_t actor) const;
    std::optional<std::size_t> living_unit_at(FormationPosition position) const;
    std::optional<FormationPosition> front(bool enemy) const;
    void check_result();

    std::vector<Unit> units;
    std::size_t first_enemy;
    ActivationQueue activations;
    std::optional<Activation> current_activation;
    std::size_t next_socket = 0;
    std::size_t next_attacker = 0;
    int round_number = 1;
    bool enemies_acting = false;
    bool damage_this_round = false;
    std::optional<BattleResult> battle_result;
    std::optional<BattleStep> action;
};

} // namespace Rogu
