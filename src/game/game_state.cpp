#include "game_state.h"

namespace Rogu {

void GameState::start_new_run()
{
    phase = GamePhase::Craft;
    area = 1;
    player_pets.clear();
    activations.clear();
    combat_log.clear();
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
