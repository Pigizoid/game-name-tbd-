#include "main_menu_scene.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace Rogu {

namespace {

constexpr char Title[] = "ROGU";
constexpr double InitialYaw = 0.42;
constexpr double SpinSpeed = 0.7;
constexpr double FullTurn = 6.283185307179586;

using Quad = std::array<Graphics::Vec3, 4>;

Quad square_at(double x, double y, double z, double half_size)
{
    return {{{x - half_size, y - half_size, z}, {x - half_size, y + half_size, z},
             {x + half_size, y + half_size, z}, {x + half_size, y - half_size, z}}};
}

void add_quad(Graphics::Mesh& mesh, const Quad& quad, Graphics::Colour colour)
{
    const int first = static_cast<int>(mesh.vertices.size());
    mesh.vertices.insert(mesh.vertices.end(), quad.begin(), quad.end());
    mesh.triangles.push_back({first, first + 1, first + 2});
    mesh.triangles.push_back({first, first + 2, first + 3});
    mesh.triangle_colours.insert(mesh.triangle_colours.end(), 2, colour);
}

Graphics::Mesh make_tile_piece()
{
    using Cell = std::array<int, 2>;
    constexpr std::array<Cell, 5> tiles{{{0, 1}, {1, 1}, {2, 1},
                                        {0, 0}, {1, 0}}};
    constexpr std::array<Cell, 4> neighbors{{{-1, 0}, {0, 1}, {1, 0}, {0, -1}}};
    constexpr double front_z = -0.32;
    constexpr double back_z = 0.32;
    const Graphics::Colour frame{122, 128, 139};
    const Graphics::Colour side{185, 190, 198};
    const Graphics::Colour inset_wall{76, 81, 91};
    const Graphics::Colour tile_face{20, 23, 29};

    Graphics::Mesh mesh;
    for (const auto& [column, row] : tiles) {
        const double x = column - 1.0;
        const double y = row - 0.5;
        const Quad front = square_at(x, y, front_z, 0.5);
        const Quad opening = square_at(x, y, front_z, 0.38);
        const Quad inset = square_at(x, y, front_z + 0.07, 0.38);
        const Quad back = square_at(x, y, back_z, 0.5);

        add_quad(mesh, inset, tile_face);
        add_quad(mesh, {back[3], back[2], back[1], back[0]}, side);
        for (std::size_t edge = 0; edge < front.size(); ++edge) {
            const std::size_t next = (edge + 1) % front.size();
            add_quad(mesh, {front[edge], front[next], opening[next], opening[edge]}, frame);
            add_quad(mesh, {opening[edge], opening[next], inset[next], inset[edge]}, inset_wall);

            const Cell neighbor{column + neighbors[edge][0], row + neighbors[edge][1]};
            if (std::find(tiles.begin(), tiles.end(), neighbor) == tiles.end()) {
                add_quad(mesh, {front[next], front[edge], back[edge], back[next]}, side);
            }
        }
    }
    return mesh;
}

void draw_rectangle(const UiRect& bounds, Graphics::Colour colour)
{
    Graphics::draw_ui_rect(bounds.x, bounds.y, bounds.width, bounds.height, colour);
}

void draw_shadow(const UiRect& bounds)
{
    const double radius_x = bounds.width / 2.0;
    const double radius_y = bounds.height / 2.0;
    for (int row = 0; row < bounds.height; ++row) {
        const double y = (row + 0.5 - radius_y) / radius_y;
        const int half_width = static_cast<int>(radius_x * std::sqrt(1.0 - y * y));
        Graphics::draw_ui_rect(bounds.x + bounds.width / 2 - half_width,
                               bounds.y + row, 2 * half_width, 1, {191, 195, 202});
    }
}

} // namespace

MainMenuScene::MainMenuScene()
    : SharedSceneHelpers("MAIN MENU", "fade-black", "fade-black"), layout(make_layout())
{
    add_button("PLAY", layout.play, SceneId::CharacterSelect,
               SceneAction::None, [](const SceneContext& context) {
                   if (context.game_state != nullptr) {
                       context.game_state->start_new_run();
                   }
               });
    add_button("UNLOCKS", layout.unlocks, SceneId::Unlocks);
    add_button("SETTINGS", layout.settings);
    add_button("QUIT", layout.quit, std::nullopt, SceneAction::QuitRequested);
}

MainMenuScene::Layout MainMenuScene::make_layout()
{
    int width = 0;
    int height = 0;
    Graphics::screen_size(width, height);

    const int centre_x = width / 2;
    const int margin = 44;
    const int button_width = 184;
    const int button_height = 54;
    const int left = margin;
    const int right = width - margin - button_width;
    const int upper_row = height * 2 / 3;
    const int lower_row = height / 6;

    Layout layout;
    layout.viewport = {0, 0, width, height};
    layout.title = {centre_x - 180, height - 116, 360, 72};
    layout.shadow = {centre_x - 158, height * 3 / 10, 316, 34};
    layout.play = {left, upper_row, button_width, button_height};
    layout.unlocks = {right, upper_row, button_width, button_height};
    layout.settings = {left, lower_row, button_width, button_height};
    layout.quit = {right, lower_row, button_width, button_height};
    return layout;
}

void MainMenuScene::enter(const SceneContext& context)
{
    SharedSceneHelpers::enter(context);
    Graphics::reset_camera();

    static const Graphics::Mesh mesh = make_tile_piece();
    spin_angle = InitialYaw;
    render_list.clear();
    Graphics::Transform transform;
    transform.position = {0.0, 0.16, 7.4};
    transform.rotation = {0.0, spin_angle, 0.0};
    tile_piece = render_list.submit(mesh, transform);
}

SceneOutput MainMenuScene::update(const SceneInput& input)
{
    spin_angle = std::fmod(spin_angle + SpinSpeed * input.delta_time, FullTurn);
    render_list.set_rotation(tile_piece, {0.0, spin_angle, 0.0});
    return SharedSceneHelpers::update(input);
}

void MainMenuScene::render()
{
    const Graphics::Colour background{255, 255, 255};
    const Graphics::Colour ink{37, 43, 54};
    draw_rectangle(layout.viewport, background);
    draw_shadow(layout.shadow);
    Graphics::render(render_list);

    const UiRect& title = layout.title;
    draw_rectangle(title, ink);
    draw_rectangle({title.x + 2, title.y + 2, title.width - 4, title.height - 4}, background);
    constexpr int scale = 6;
    constexpr int text_width = (6 * (sizeof(Title) - 1) - 1) * scale;
    constexpr int text_height = 7 * scale;
    Graphics::draw_ui_text(title.x + (title.width - text_width) / 2,
                           title.y + (title.height - text_height) / 2, Title, ink, scale);
    draw_buttons();
}

} // namespace Rogu
