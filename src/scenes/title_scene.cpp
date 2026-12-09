#include "title_scene.h"

#include <cstdio>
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

void TitleScene::enter(const SceneContext& scene_context)
{
    context = scene_context;
    pressed_control = 0;
    mouse_is_down = false;
    last_debug_hover = -1;
    last_debug_mouse_down = false;
    std::cout << "[scene] ENTER MAIN MENU buttons=4\n"
              << "[button] MAIN MENU index=1 label=\"PLAY\"\n"
              << "[button] MAIN MENU index=2 label=\"UNLOCKS\"\n"
              << "[button] MAIN MENU index=3 label=\"SETTINGS\"\n"
              << "[button] MAIN MENU index=4 label=\"QUIT\"\n";
    std::cout.flush();
}

void TitleScene::leave()
{
}

SceneOutput TitleScene::update(const SceneInput& input)
{
    constexpr int button_x = 300;
    constexpr int button_width = 200;
    constexpr int button_height = 70;

    mouse_is_down = input.left_mouse_down;
    hovered_control = 0;
    if (inside(input.mouse_x, input.mouse_y, button_x, 420,
               button_width, button_height)) {
        hovered_control = 1;
    } else if (inside(input.mouse_x, input.mouse_y, button_x, 320,
                      button_width, button_height)) {
        hovered_control = 2;
    } else if (inside(input.mouse_x, input.mouse_y, button_x, 220,
                      button_width, button_height)) {
        hovered_control = 3;
    } else if (inside(input.mouse_x, input.mouse_y, button_x, 120,
                      button_width, button_height)) {
        hovered_control = 4;
    }

    if (hovered_control != last_debug_hover ||
        input.left_mouse_down != last_debug_mouse_down ||
        input.left_mouse_pressed || input.left_mouse_released) {
        std::cout << "[mouse] scene=MAIN MENU pos=(" << input.mouse_x << ","
                  << input.mouse_y << ") hover=" << hovered_control
                  << " pressed=" << (input.left_mouse_pressed ? 1 : 0)
                  << " held=" << (input.left_mouse_down ? 1 : 0)
                  << " released=" << (input.left_mouse_released ? 1 : 0)
                  << " active_button=" << pressed_control << '\n';
        std::cout.flush();
        last_debug_hover = hovered_control;
        last_debug_mouse_down = input.left_mouse_down;
    }
    last_debug_mouse_x = input.mouse_x;
    last_debug_mouse_y = input.mouse_y;

    if (input.left_mouse_pressed && hovered_control != 0) {
        pressed_control = hovered_control;
    }

    if (!input.left_mouse_released || pressed_control == 0 ||
        pressed_control != hovered_control) {
        return {};
    }

    const int released_control = pressed_control;
    pressed_control = 0;

    std::cout << "[button] ACTIVATE scene=MAIN MENU index="
              << released_control << '\n';
    std::cout.flush();

    if (released_control == 1) {
        if (context.game_state != nullptr) {
            context.game_state->start_new_run();
        }
        return {SceneAction::PlayRequested, SceneId::CharacterSelect,
                SceneTransitionPolicy::Recreate};
    }

    if (released_control == 2) {
        return {SceneAction::None, SceneId::Unlocks,
                SceneTransitionPolicy::Recreate};
    }

    if (released_control == 4) {
        return {SceneAction::QuitRequested, std::nullopt,
                SceneTransitionPolicy::Recreate};
    }

    return {};
}

void TitleScene::render()
{
    int screen_width = 0;
    int screen_height = 0;
    Graphics::screen_size(screen_width, screen_height);
    Graphics::render(render_list);
    Graphics::draw_ui_rect(0, 0, screen_width, screen_height,
                           {22, 27, 45, 1.0});
    Graphics::draw_ui_text(286, 620, "ROGU", {240, 245, 255, 1.0}, 8);
    Graphics::draw_ui_text(330, 570, "MAIN MENU", {180, 200, 225, 1.0}, 3);

    Graphics::draw_ui_rect(300, 420, 200, 70,
                           pressed_control == 1 && mouse_is_down
                               ? Graphics::Colour{35, 75, 125, 1.0}
                               : hovered_control == 1
                                   ? Graphics::Colour{90, 170, 235, 1.0}
                                   : Graphics::Colour{55, 105, 165, 1.0});
    Graphics::draw_ui_rect(300, 320, 200, 70,
                           pressed_control == 2 && mouse_is_down
                               ? Graphics::Colour{35, 75, 125, 1.0}
                               : hovered_control == 2
                                   ? Graphics::Colour{90, 170, 235, 1.0}
                                   : Graphics::Colour{55, 105, 165, 1.0});
    Graphics::draw_ui_rect(300, 220, 200, 70,
                           pressed_control == 3 && mouse_is_down
                               ? Graphics::Colour{35, 75, 125, 1.0}
                               : hovered_control == 3
                                   ? Graphics::Colour{90, 170, 235, 1.0}
                                   : Graphics::Colour{55, 105, 165, 1.0});
    Graphics::draw_ui_rect(300, 120, 200, 70,
                           pressed_control == 4 && mouse_is_down
                               ? Graphics::Colour{85, 45, 55, 1.0}
                               : hovered_control == 4
                                   ? Graphics::Colour{150, 90, 90, 1.0}
                                   : Graphics::Colour{105, 65, 75, 1.0});
    Graphics::draw_ui_text(366, 445, "PLAY", {255, 255, 255, 1.0}, 4);
    Graphics::draw_ui_text(330, 345, "UNLOCKS", {255, 255, 255, 1.0}, 4);
    Graphics::draw_ui_text(340, 245, "SETTINGS", {255, 255, 255, 1.0}, 4);
    Graphics::draw_ui_text(370, 145, "QUIT", {255, 255, 255, 1.0}, 4);

    char debug_text[160] = {};
    std::snprintf(debug_text, sizeof(debug_text),
                  "DEBUG mouse=(%d,%d) hover=%d active=%d down=%d",
                  last_debug_mouse_x, last_debug_mouse_y, hovered_control,
                  pressed_control, mouse_is_down ? 1 : 0);
    Graphics::draw_ui_rect(20, 20, screen_width - 40, 45,
                           {0, 0, 0, 0.88});
    Graphics::draw_ui_text(40, 35, debug_text, {255, 240, 80, 1.0}, 2);
}

} // namespace Rogu
