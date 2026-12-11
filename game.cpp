#include "rogu_graphics.h"
#include "src/content/content_registry.h"
#include "src/game/game_state.h"
#include "src/presentation/scene.h"
#include "src/scenes/test_cube_scene.h"
#include "src/scenes/pause_scene.h"
#include "src/scenes/main_menu_scene.h"
#include "src/scenes/character_select_scene.h"
#include "src/scenes/craft_scene.h"
#include "src/scenes/battle_route_scene.h"
#include "src/scenes/battle_scene.h"
#include "src/scenes/loot_scene.h"
#include "src/scenes/event_route_scene.h"
#include "src/scenes/event_scene.h"
#include "src/scenes/well_scene.h"
#include "src/scenes/game_over_scene.h"
#include "src/scenes/victory_scene.h"
#include "src/scenes/unlocks_scene.h"

#include <array>
#include <chrono>
#include <utility>
#include <vector>

// Build the game without a separate console window. Omit -mwindows for console debugging.
// g++ -mwindows -std=c++17 -O3 game.cpp rogu_graphics.cpp src/content/content_registry.cpp src/content/scene.cpp src/game/activation.cpp src/game/game_state.cpp src/presentation/scene.cpp src/scenes/test_cube_scene.cpp src/scenes/shared_scene_helpers.cpp src/scenes/main_menu_scene.cpp src/scenes/character_select_scene.cpp src/scenes/craft_scene.cpp src/scenes/battle_route_scene.cpp src/scenes/battle_scene.cpp src/scenes/loot_scene.cpp src/scenes/event_route_scene.cpp src/scenes/event_scene.cpp src/scenes/well_scene.cpp src/scenes/game_over_scene.cpp src/scenes/victory_scene.cpp src/scenes/unlocks_scene.cpp src/scenes/pause_scene.cpp -o game.exe -lgdi32 -lole32 -luuid -lwindowscodecs -luser32

namespace {

Rogu::SceneInput read_scene_input(double delta_time)
{
    Rogu::SceneInput result;
    result.delta_time = delta_time;
    Graphics::cursor_position(result.mouse_x, result.mouse_y);

    int width = 0;
    int height = 0;
    Graphics::screen_size(width, height);
    (void)width;
    result.mouse_y = height - 1 - result.mouse_y;
    result.left_mouse_pressed =
        Graphics::mouse_button_pressed(Graphics::MouseButton::Left);
    result.left_mouse_down =
        Graphics::mouse_button_held(Graphics::MouseButton::Left);
    result.left_mouse_released =
        Graphics::mouse_button_released(Graphics::MouseButton::Left);

    const Graphics::Input& input = Graphics::get_input();
    const std::array<std::pair<Rogu::SceneKey, Graphics::Key>, 14> keys = {{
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
        {Rogu::SceneKey::P, Graphics::Key::P},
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
                          [] { return std::make_unique<Rogu::MainMenuScene>(); });
    scenes.register_scene(Rogu::SceneId::TestCube,
                          [] { return std::make_unique<Rogu::TestCubeScene>(); });
    scenes.register_scene(Rogu::SceneId::CharacterSelect, [] {
        return std::make_unique<Rogu::CharacterSelectScene>();
    });
    scenes.register_scene(Rogu::SceneId::Craft, [] {
        return std::make_unique<Rogu::CraftScene>();
    });
    scenes.register_scene(Rogu::SceneId::BattleRouteSelection, [] {
        return std::make_unique<Rogu::BattleRouteScene>();
    });
    scenes.register_scene(Rogu::SceneId::Battle, [] {
        return std::make_unique<Rogu::BattleScene>();
    });
    scenes.register_scene(Rogu::SceneId::Loot, [] {
        return std::make_unique<Rogu::LootScene>();
    });
    scenes.register_scene(Rogu::SceneId::EventRouteSelection, [] {
        return std::make_unique<Rogu::EventRouteScene>();
    });
    scenes.register_scene(Rogu::SceneId::Event, [] {
        return std::make_unique<Rogu::EventScene>();
    });
    scenes.register_scene(Rogu::SceneId::Well, [] {
        return std::make_unique<Rogu::WellScene>();
    });
    scenes.register_scene(Rogu::SceneId::GameOver, [] {
        return std::make_unique<Rogu::GameOverScene>();
    });
    scenes.register_scene(Rogu::SceneId::Victory, [] {
        return std::make_unique<Rogu::VictoryScene>();
    });
    scenes.register_scene(Rogu::SceneId::Unlocks, [] {
        return std::make_unique<Rogu::UnlocksScene>();
    });
    scenes.register_scene(Rogu::SceneId::Pause, [] {
        return std::make_unique<Rogu::PauseScene>();
    });
    scenes.start(Rogu::SceneId::Title, context);

    auto previous_frame = std::chrono::steady_clock::now();
    while (!Graphics::should_close()) {
        Graphics::poll_events();
        if (Graphics::should_close()) {
            break;
        }
        const auto frame = std::chrono::steady_clock::now();
        const double delta_time = std::chrono::duration<double>(frame - previous_frame).count();
        previous_frame = frame;
        const Rogu::SceneInput input = read_scene_input(delta_time);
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
