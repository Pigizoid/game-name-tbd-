#include "rogu_graphics.h"
#include "src/content/content_registry.h"
#include "src/game/game_state.h"
#include "src/presentation/scene.h"
#include "src/scenes/test_cube_scene.h"
#include "src/scenes/title_scene.h"
#include "src/scenes/pause_scene.h"
#include "src/scenes/placeholder_scene.h"

#include <array>
#include <utility>
#include <vector>

//g++ -std=c++17 -O3 game.cpp rogu_graphics.cpp src/content/content_registry.cpp src/content/scene.cpp src/game/activation.cpp src/game/game_state.cpp src/presentation/scene.cpp src/scenes/title_scene.cpp src/scenes/test_cube_scene.cpp src/scenes/placeholder_scene.cpp src/scenes/pause_scene.cpp -o game.exe -lgdi32 -lole32 -luuid -lwindowscodecs -luser32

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
                          [] { return std::make_unique<Rogu::TitleScene>(); });
    scenes.register_scene(Rogu::SceneId::TestCube,
                          [] { return std::make_unique<Rogu::TestCubeScene>(); });
    scenes.register_scene(Rogu::SceneId::CharacterSelect, [] {
        return std::make_unique<Rogu::PlaceholderScene>(
            Rogu::SceneId::CharacterSelect, "CHARACTER SELECT",
            std::vector<Rogu::PlaceholderButton>{
                {"START RUN", Rogu::SceneId::Craft},
                {"BACK", Rogu::SceneId::Title}});
    });
    scenes.register_scene(Rogu::SceneId::Craft, [] {
        return std::make_unique<Rogu::PlaceholderScene>(
            Rogu::SceneId::Craft, "CRAFT",
            std::vector<Rogu::PlaceholderButton>{
                {"CHOOSE BATTLE", Rogu::SceneId::BattleRouteSelection},
                {"MAIN MENU", Rogu::SceneId::Title}});
    });
    scenes.register_scene(Rogu::SceneId::BattleRouteSelection, [] {
        return std::make_unique<Rogu::PlaceholderScene>(
            Rogu::SceneId::BattleRouteSelection, "CHOOSE A BATTLE",
            std::vector<Rogu::PlaceholderButton>{
                {"BATTLE 1", Rogu::SceneId::Battle},
                {"BATTLE 2", Rogu::SceneId::Battle},
                {"BATTLE 3", Rogu::SceneId::Battle},
                {"BACK", Rogu::SceneId::Craft}});
    });
    scenes.register_scene(Rogu::SceneId::Battle, [] {
        return std::make_unique<Rogu::PlaceholderScene>(
            Rogu::SceneId::Battle, "BATTLE",
            std::vector<Rogu::PlaceholderButton>{
                {"WIN BATTLE", Rogu::SceneId::Loot},
                {"LOSE BATTLE", Rogu::SceneId::GameOver}});
    });
    scenes.register_scene(Rogu::SceneId::Loot, [] {
        return std::make_unique<Rogu::PlaceholderScene>(
            Rogu::SceneId::Loot, "LOOT / BATTLE RESULTS",
            std::vector<Rogu::PlaceholderButton>{
                {"CHOOSE EVENT", Rogu::SceneId::EventRouteSelection}});
    });
    scenes.register_scene(Rogu::SceneId::EventRouteSelection, [] {
        return std::make_unique<Rogu::PlaceholderScene>(
            Rogu::SceneId::EventRouteSelection, "CHOOSE AN EVENT",
            std::vector<Rogu::PlaceholderButton>{
                {"EVENT 1", Rogu::SceneId::Event},
                {"EVENT 2", Rogu::SceneId::Event},
                {"EVENT 3", Rogu::SceneId::Event},
                {"BACK", Rogu::SceneId::Loot}});
    });
    scenes.register_scene(Rogu::SceneId::Event, [] {
        return std::make_unique<Rogu::PlaceholderScene>(
            Rogu::SceneId::Event, "EVENT",
            std::vector<Rogu::PlaceholderButton>{
                {"COMPLETE EVENT", Rogu::SceneId::Well},
                {"DISCOVER PET", Rogu::SceneId::Well}});
    });
    scenes.register_scene(Rogu::SceneId::Well, [] {
        return std::make_unique<Rogu::PlaceholderScene>(
            Rogu::SceneId::Well, "WELL / BUCKET",
            std::vector<Rogu::PlaceholderButton>{
                {"CONFIRM RESOURCES", Rogu::SceneId::Craft}});
    });
    scenes.register_scene(Rogu::SceneId::GameOver, [] {
        return std::make_unique<Rogu::PlaceholderScene>(
            Rogu::SceneId::GameOver, "GAME OVER",
            std::vector<Rogu::PlaceholderButton>{
                {"RESTART", Rogu::SceneId::CharacterSelect},
                {"MAIN MENU", Rogu::SceneId::Title}});
    });
    scenes.register_scene(Rogu::SceneId::Victory, [] {
        return std::make_unique<Rogu::PlaceholderScene>(
            Rogu::SceneId::Victory, "VICTORY",
            std::vector<Rogu::PlaceholderButton>{
                {"CONTINUE ENDLESS", Rogu::SceneId::Craft},
                {"MAIN MENU", Rogu::SceneId::Title}});
    });
    scenes.register_scene(Rogu::SceneId::Unlocks, [] {
        return std::make_unique<Rogu::PlaceholderScene>(
            Rogu::SceneId::Unlocks, "UNLOCKS",
            std::vector<Rogu::PlaceholderButton>{
                {"BACK", Rogu::SceneId::Title}});
    });
    scenes.register_scene(Rogu::SceneId::Pause, [] {
        return std::make_unique<Rogu::PauseScene>();
    });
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
