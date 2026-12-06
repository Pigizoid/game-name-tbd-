#include "title_scene.h"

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
}

void TitleScene::leave()
{
}

SceneOutput TitleScene::update(const SceneInput& input)
{
    constexpr int button_x = 300;
    constexpr int button_width = 200;
    constexpr int button_height = 70;

    hovered_control = 0;
    if (inside(input.mouse_x, input.mouse_y, button_x, 420,
               button_width, button_height)) {
        hovered_control = 1;
    } else if (inside(input.mouse_x, input.mouse_y, button_x, 320,
                      button_width, button_height)) {
        hovered_control = 2;
    }

    if (input.left_mouse_pressed &&
        inside(input.mouse_x, input.mouse_y, button_x, 420,
               button_width, button_height)) {
        return {SceneAction::PlayRequested, SceneId::TestCube,
                SceneTransitionPolicy::Recreate};
    }

    if (input.left_mouse_pressed &&
        inside(input.mouse_x, input.mouse_y, button_x, 320,
               button_width, button_height)) {
        return {SceneAction::SettingsRequested, std::nullopt,
                SceneTransitionPolicy::Preserve};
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

    Graphics::draw_ui_rect(300, 420, 200, 70,
                           hovered_control == 1
                               ? Graphics::Colour{90, 170, 235, 1.0}
                               : Graphics::Colour{55, 105, 165, 1.0});
    Graphics::draw_ui_rect(300, 320, 200, 70,
                           hovered_control == 2
                               ? Graphics::Colour{90, 170, 235, 1.0}
                               : Graphics::Colour{55, 105, 165, 1.0});
    Graphics::draw_ui_text(366, 445, "PLAY", {255, 255, 255, 1.0}, 4);
    Graphics::draw_ui_text(330, 345, "SETTINGS", {255, 255, 255, 1.0}, 4);
}

} // namespace Rogu
