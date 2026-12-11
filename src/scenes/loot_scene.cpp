#include "loot_scene.h"

namespace Rogu {

LootScene::LootScene()
    : SharedSceneHelpers("LOOT / BATTLE RESULTS")
{
    // Button bounds are {x, y, width, height}.
    add_button("CHOOSE EVENT", {260, 520, 280, 60}, SceneId::EventRouteSelection);
}

void LootScene::render()
{
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    Graphics::draw_ui_rect(0, 0, width, height, {64,49,25, 1.0});
    Graphics::draw_ui_text(40, height - 75, "LOOT / BATTLE RESULTS", {240, 245, 255, 1.0}, 5);
    draw_buttons();
}

} // namespace Rogu
