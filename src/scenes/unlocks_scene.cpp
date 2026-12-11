#include "unlocks_scene.h"

namespace Rogu {

UnlocksScene::UnlocksScene()
    : SharedSceneHelpers("UNLOCKS")
{
    // Button bounds are {x, y, width, height}.
    add_button("BACK", {260, 520, 280, 60}, SceneId::Title);
}

void UnlocksScene::render()
{
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    Graphics::draw_ui_rect(0, 0, width, height, {42,35,67, 1.0});
    Graphics::draw_ui_text(40, height - 75, "UNLOCKS", {240, 245, 255, 1.0}, 5);
    draw_buttons();
}

} // namespace Rogu
