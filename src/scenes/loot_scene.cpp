#include "loot_scene.h"

#include "../presentation/battle_visuals.h"

namespace Rogu {

namespace {

std::optional<ResourceId> draw_rewards(const std::vector<ResourceId>& items, int x, int y,
                                       int mouse_x, int mouse_y)
{
    std::optional<ResourceId> hovered;
    for (auto item : items) {
        const bool over = mouse_x >= x && mouse_x < x + BattleLootSquare &&
                          mouse_y >= y && mouse_y < y + BattleLootSquare;
        draw_battle_loot(item, x, y, over);
        if (over) {
            hovered = item;
        }
        x += BattleLootStep;
    }
    return hovered;
}

} // namespace

LootScene::LootScene()
    : SharedSceneHelpers("LOOT / BATTLE RESULTS")
{
    // Button bounds are {x, y, width, height}.
    add_button("CHOOSE EVENT", {260, 101, 280, 60}, SceneId::EventRouteSelection);
}

SceneOutput LootScene::update(const SceneInput& input)
{
    mouse_x = input.mouse_x;
    mouse_y = input.mouse_y;
    return SharedSceneHelpers::update(input);
}

void LootScene::render()
{
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    Graphics::draw_ui_rect(0, 0, width, height, {34, 30, 26});
    Graphics::draw_ui_text(40, height - 75, "BATTLE LOOT", {240, 224, 187}, 5);
    const auto& context = scene_context();
    const auto* state = context.game_state;
    const auto* battle = state && state->phase == GamePhase::Loot ? state->current_battle() : nullptr;
    if (battle) {
        constexpr int GuaranteedX = 160;
        constexpr int BonusX = 470;
        constexpr Graphics::Colour Cream{240, 224, 187};
        constexpr Graphics::Colour Gold{221, 170, 98};
        constexpr Graphics::Colour Muted{169, 181, 164};
        Graphics::draw_ui_text(46, 656, "ENEMY", Muted, 2);
        Graphics::draw_ui_text(GuaranteedX, 656, "GUARANTEED", Gold, 2);
        Graphics::draw_ui_text(BonusX, 656, "BONUS", Gold, 2);
        int y = 584;
        const ResourceDefinition* hovered_loot = nullptr;
        for (const auto& enemy : battle->enemies) {
            Graphics::draw_ui_rect(40, y - 8, 720, 62, {55, 48, 37});
            Graphics::draw_ui_text(46, y + 16, enemy.name, Cream, 2);
            const auto guaranteed = draw_rewards(enemy.guaranteed_loot, GuaranteedX, y, mouse_x, mouse_y);
            const auto bonus = draw_rewards(enemy.bonus_loot, BonusX, y, mouse_x, mouse_y);
            if (enemy.guaranteed_loot.empty()) {
                Graphics::draw_ui_text(GuaranteedX, y + 18, "NONE", Muted, 1);
            }
            if (enemy.bonus_loot.empty()) {
                Graphics::draw_ui_text(BonusX, y + 18, "NONE", Muted, 1);
            }
            const auto item = guaranteed ? guaranteed : bonus;
            if (item && context.content) {
                hovered_loot = context.content->find_resource(*item);
            }
            y -= 75;
        }
        if (hovered_loot) {
            draw_battle_loot_card(*hovered_loot, 163, 177);
        }
    }
    draw_buttons();
}

} // namespace Rogu
