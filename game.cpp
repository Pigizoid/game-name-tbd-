#include "rogu_graphics.h"
#include "src/content/content_registry.h"
#include "src/game/game_state.h"
#include "src/presentation/scene.h"
#include "src/scenes/test_cube_scene.h"
#include "src/scenes/title_scene.h"

#include <array>
#include <utility>

namespace {

Rogu::SceneInput read_scene_input()
{
    Rogu::SceneInput result;
    result.delta_time = Graphics::delta_time();
    Graphics::cursor_position(result.mouse_x, result.mouse_y);

    int width = 0;
    int height = 0;
    Graphics::screen_size(width, height);
    (void)width;
    result.mouse_y = height - 1 - result.mouse_y;
    result.left_mouse_pressed =
        Graphics::mouse_button_pressed(Graphics::MouseButton::Left);

    const Graphics::Input& input = Graphics::get_input();
    const std::array<std::pair<Rogu::SceneKey, Graphics::Key>, 13> keys = {{
        {Rogu::SceneKey::W, Graphics::Key::W},
        {Rogu::SceneKey::A, Graphics::Key::A},
        {Rogu::SceneKey::S, Graphics::Key::S},
        {Rogu::SceneKey::D, Graphics::Key::D},
        {Rogu::SceneKey::Z, Graphics::Key::Z},
        {Rogu::SceneKey::X, Graphics::Key::X},
        {Rogu::SceneKey::U, Graphics::Key::U},
        {Rogu::SceneKey::H, Graphics::Key::H},
        {Rogu::SceneKey::J, Graphics::Key::J},
        {Rogu::SceneKey::K, Graphics::Key::K},
        {Rogu::SceneKey::Y, Graphics::Key::Y},
        {Rogu::SceneKey::I, Graphics::Key::I},
        {Rogu::SceneKey::Escape, Graphics::Key::Escape}
    }};
    for (const auto& [scene_key, graphics_key] : keys) {
        result.keys_down[static_cast<std::size_t>(scene_key)] =
            input.key_down(graphics_key);
    }
    return result;
}

} // namespace

int main()
{
    if (!Graphics::init()) {
        return 1;
    }

    Rogu::GameState game_state;
    Rogu::ContentRegistry content;
    Rogu::SceneContext context{&game_state, &content};
    Rogu::SceneManager scenes;
    scenes.register_scene(Rogu::SceneId::Title,
                          [] { return std::make_unique<Rogu::TitleScene>(); });
    scenes.register_scene(Rogu::SceneId::TestCube,
                          [] { return std::make_unique<Rogu::TestCubeScene>(); });
    scenes.start(Rogu::SceneId::Title, context);

    while (!Graphics::should_close()) {
        Graphics::poll_events();
        const Rogu::SceneInput input = read_scene_input();
        const Rogu::SceneOutput output = scenes.update(input);
        if (output.action == Rogu::SceneAction::QuitRequested) {
            break;
        }
        scenes.apply(output);

        Graphics::begin_frame();
        scenes.render();
        Graphics::present();
    }

    Graphics::shutdown();
    return 0;
}
