#include "character_select_scene.h"

namespace Rogu {

CharacterSelectScene::CharacterSelectScene()
    : SharedSceneHelpers("CHARACTER SELECT", "fade-black", "fade-black")
{
    // Button bounds are {x, y, width, height}.
    add_button("START RUN", {260, 520, 280, 60}, SceneId::Craft);
    add_button("BACK", {260, 440, 280, 60}, SceneId::Title);
}

void CharacterSelectScene::render()
{
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    Graphics::draw_ui_rect(0, 0, width, height, {38,58,78, 1.0});
    Graphics::draw_ui_text(40, height - 75, "CHARACTER SELECT", {240, 245, 255, 1.0}, 5);
    draw_buttons();
}

} // namespace Rogu
