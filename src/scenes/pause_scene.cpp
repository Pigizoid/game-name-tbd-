#include "pause_scene.h"
#include "scene_ui.h"

#include <iostream>

namespace Rogu {

PauseScene::PauseScene()
    : SharedSceneHelpers("PAUSED", {
          {"RESUME", std::nullopt, SceneAction::BackRequested,
           270, 250, 260, 65}})
{
}

namespace {

bool inside(int x, int y, int button_x, int button_y,
            int button_width, int button_height)
{
    return x >= button_x && x < button_x + button_width &&
           y >= button_y && y < button_y + button_height;
}

} // namespace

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
    draw_scene_button(scene_buttons()[0], 0, hovered_button(), pressed_button(),
                      mouse_is_down());
    Graphics::draw_ui_text(250, 180, "Press P to resume", {220, 230, 240, 1.0}, 2);
}

} // namespace Rogu
