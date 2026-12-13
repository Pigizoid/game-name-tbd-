#pragma once

#include "activation.h"

#include <string>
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

struct GameState
{
    GamePhase phase = GamePhase::Boot;
    int area = 0;
    CharacterId selected_character = CharacterId::Keeper;
    std::vector<PetState> player_pets;
    ActivationQueue activations;
    std::vector<std::string> combat_log;

    void start_new_run();
    void begin_battle();
    void queue_activation(Activation activation);
    void resolve_pending_activations();
};

} // namespace Rogu
