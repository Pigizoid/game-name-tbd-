#include "battle_scene.h"

#include "../presentation/battle_visuals.h"
#include "../presentation/combat_stat_visuals.h"

namespace Rogu {

BattleScene::BattleScene()
    : SharedSceneHelpers("BATTLE")
{
    // Button bounds are {x, y, width, height}.
    add_button("WIN BATTLE", {105, 101, 280, 60}, SceneId::Loot, SceneAction::None,
               [](const SceneContext& context) {
                   if (context.game_state) {
                       context.game_state->finish_battle(true);
                   }
               });
    add_button("LOSE BATTLE", {415, 101, 280, 60}, SceneId::GameOver, SceneAction::None,
               [](const SceneContext& context) {
                   if (context.game_state) {
                       context.game_state->finish_battle(false);
                   }
               });
}

void BattleScene::render()
{
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    Graphics::draw_ui_rect(0, 0, width, height, {65,28,36, 1.0});
    Graphics::draw_ui_text(40, height - 75, "BATTLE", {240, 245, 255, 1.0}, 5);
    const auto* state = scene_context().game_state;
    if (const auto* battle = state ? state->current_battle() : nullptr) {
        const int count = static_cast<int>(battle->enemies.size());
        const int spacing = std::min(180, (width - 64) / count);
        const int first = width / 2 - (count - 1) * spacing / 2;
        for (std::size_t i = 0; i < battle->enemies.size(); ++i) {
            const auto& enemy = battle->enemies[i];
            const int x = first + static_cast<int>(i) * spacing;
            draw_battle_enemy(enemy, x, 336, std::min(140, spacing - 8));
            Graphics::draw_ui_text(x - 45, 288, enemy.name, {240, 224, 187}, 2);
            draw_combat_stats(x - 45, 265, enemy.stats, HealthDisplay::Current, 1);
        }
    }
    draw_buttons();
}

} // namespace Rogu
