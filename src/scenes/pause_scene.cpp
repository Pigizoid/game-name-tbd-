#include "pause_scene.h"

#include <iostream>

namespace Rogu {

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
    cube_scene.enter(context);
    hovered_control = 0;
    pressed_control = false;
    mouse_is_down = false;
    std::cout << "[scene] ENTER PAUSE buttons=1\n"
              << "[button] PAUSE index=1 label=\"RESUME\"\n";
    std::cout.flush();
}

void PauseScene::leave()
{
    cube_scene.leave();
}

SceneOutput PauseScene::update(const SceneInput& input)
{
    cube_scene.update(input);
    mouse_is_down = input.left_mouse_down;

    constexpr int button_x = 270;
    constexpr int button_y = 250;
    constexpr int button_width = 260;
    constexpr int button_height = 65;
    hovered_control = inside(input.mouse_x, input.mouse_y, button_x, button_y,
                              button_width, button_height) ? 1 : 0;
    if (input.left_mouse_pressed && hovered_control == 1) {
        pressed_control = true;
        std::cout << "[mouse] scene=PAUSE press resume pos=("
                  << input.mouse_x << "," << input.mouse_y << ")\n";
        std::cout.flush();
    }
    if (input.left_mouse_released && pressed_control && hovered_control == 1) {
        pressed_control = false;
        std::cout << "[button] ACTIVATE scene=PAUSE label=\"RESUME\"\n";
        std::cout.flush();
        return {SceneAction::BackRequested, std::nullopt,
                SceneTransitionPolicy::Preserve};
    }
    if (input.left_mouse_released) {
        pressed_control = false;
    }
    return {};
}

void PauseScene::render()
{
    int screen_width = 0;
    int screen_height = 0;
    Graphics::screen_size(screen_width, screen_height);
    cube_scene.render();
    Graphics::draw_ui_rect(0, 0, screen_width, screen_height,
                           {8, 12, 25, 0.78});
    Graphics::draw_ui_text(320, 610, "PAUSED", {255, 255, 255, 1.0}, 6);
    Graphics::draw_ui_text(245, 560, "3D cube pause environment",
                           {175, 200, 225, 1.0}, 2);
    Graphics::draw_ui_rect(270, 250, 260, 65,
                           pressed_control && mouse_is_down
                               ? Graphics::Colour{35, 75, 125, 1.0}
                               : hovered_control == 1
                                   ? Graphics::Colour{90, 170, 235, 1.0}
                                   : Graphics::Colour{55, 105, 165, 1.0});
    Graphics::draw_ui_text(350, 273, "RESUME", {255, 255, 255, 1.0}, 3);
    Graphics::draw_ui_text(250, 180, "Press P to resume", {220, 230, 240, 1.0}, 2);
}

} // namespace Rogu
