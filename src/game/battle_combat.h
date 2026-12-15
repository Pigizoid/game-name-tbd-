#pragma once

#include "activation.h"

namespace Rogu {

struct BattleOffer;
struct ResourceDefinition;
class ContentRegistry;

enum class BattleResult { Victory, Defeat, Stalemate };
enum class BattleImpactKind { Damage, Healing, Shield, Frenzy };
enum class BattleInaction
{
    None, FullHealth, NoTarget, ZeroAttack, NoLinkedTile, LinkedTileUnavailable, NoLinkedOutcomes, NoEffect
};

struct BattleStep
{
    std::size_t actor;
    ResourceId resource;
    GridPosition tile;
    std::size_t socket;
    bool trigger = false;
    bool frenzy_hit = false;
    BattleInaction inaction = BattleInaction::None;
};

struct BattleImpact
{
    std::size_t actor;
    std::size_t target;
    BattleImpactKind kind;
    int amount;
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
    const CombatStats& unit_stats(std::size_t actor) const { return units[actor].stats; }
    const PetGrid& unit_grid(std::size_t actor) const { return units[actor].grid; }
    std::size_t enemy_actor_index(std::size_t slot) const { return first_enemy + slot; }
    bool enemy_actor(std::size_t actor) const { return actor >= first_enemy; }
    std::optional<std::size_t> front_slot(bool enemy) const;
    void step(const ContentRegistry& content);
    const std::optional<BattleStep>& last_action() const { return action; }
    const std::optional<BattleImpact>& pending_impact() const { return impact; }
    std::vector<std::vector<ResourceId>> pending_chain(const ContentRegistry& content) const;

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
    bool queue_next_phase_actor();
    void listen(std::size_t actor, ResourceId trigger);
    bool can_activate(const Activation& activation) const;
    const ResourceDefinition* executable_outcome(std::optional<ResourceId> resource,
                                                  const ContentRegistry& content) const;
    bool next_outcome(const ContentRegistry& content);
    BattleInaction resolve_outcome(std::size_t actor, GridPosition cell, const ResourceDefinition& resource,
                                   const ContentRegistry& content);
    bool hit_enemy(std::size_t actor, std::optional<FormationPosition> position, int damage,
                   BattleImpactKind kind = BattleImpactKind::Damage);
    BattleInaction heal_unit(std::size_t actor, FormationPosition position, int amount);
    void queue_frenzy_hit();
    void land_impact();
    FormationPosition position_of(std::size_t actor) const;
    std::optional<std::size_t> living_unit_at(FormationPosition position) const;
    std::optional<FormationPosition> front(bool enemy) const;
    void check_result();

    std::vector<Unit> units;
    std::size_t first_enemy;
    ActivationQueue activations;
    std::optional<Activation> current_activation;
    std::size_t next_socket = 0;
    std::size_t next_phase_actor = 0;
    int round_number = 1;
    bool enemies_acting = false;
    bool damage_this_round = false;
    std::optional<BattleResult> battle_result;
    std::optional<BattleStep> action;
    std::optional<BattleImpact> impact;
};

} // namespace Rogu
