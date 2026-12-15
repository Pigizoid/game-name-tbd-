#include "well_scene.h"

namespace Rogu {

WellScene::WellScene()
    : SharedSceneHelpers("WELL / BUCKET")
{
    // Button bounds are {x, y, width, height}.
    add_button("CONFIRM RESOURCES", {260, 520, 280, 60}, SceneId::Craft, SceneAction::None,
               [](const SceneContext& context) {
                   if (context.game_state) {
                       context.game_state->advance_area();
                   }
               });
}

void WellScene::render()
{
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    Graphics::draw_ui_rect(0, 0, width, height, {30,55,70, 1.0});
    Graphics::draw_ui_text(40, height - 75, "WELL / BUCKET", {240, 245, 255, 1.0}, 5);
    draw_buttons();
}

} // namespace Rogu
