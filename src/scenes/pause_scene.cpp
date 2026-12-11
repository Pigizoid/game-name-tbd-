#include "pause_scene.h"

namespace Rogu {

PauseScene::PauseScene()
    : SharedSceneHelpers("PAUSED")
{
    // Button bounds are {x, y, width, height}.
    add_button("RESUME", {270, 250, 260, 65}, std::nullopt, SceneAction::BackRequested);
}

void PauseScene::enter(const SceneContext& context)
{
    SharedSceneHelpers::enter(context);
    cube_scene.enter(context);
}

void PauseScene::leave()
{
    SharedSceneHelpers::leave();
    cube_scene.leave();
}

SceneOutput PauseScene::update(const SceneInput& input)
{
    cube_scene.update(input);
    return SharedSceneHelpers::update(input);
}

void PauseScene::render()
{
    int screen_width = 0;
    int screen_height = 0;
    Graphics::screen_size(screen_width, screen_height);
    cube_scene.render();
    Graphics::draw_ui_rect(0, 0, screen_width, screen_height,
                           {8, 12, 25, 0.78});
    Graphics::draw_ui_text(320, 610, scene_title(), {255, 255, 255, 1.0}, 6);
    Graphics::draw_ui_text(245, 560, "3D cube pause environment",
                           {175, 200, 225, 1.0}, 2);
    draw_buttons();
    Graphics::draw_ui_text(250, 180, "Press P to resume", {220, 230, 240, 1.0}, 2);
}

} // namespace Rogu
