#include "character_select_scene.h"
#include "../presentation/resource_visuals.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>
#include <utility>
#include <vector>

namespace Rogu {

namespace {

using Graphics::Colour;
using Graphics::Mesh;
using Graphics::Vec3;

constexpr Vec3 WardrobePosition{0.0, 0.24, 9.2};
constexpr double CabinetFloor = -2.10;
constexpr double Hinge = 1.82;
constexpr double DoorSwing = 2;
constexpr double CameraTravel = 2.0;
constexpr double DoorCameraOffset = 1.5;
constexpr double DoorCameraPullback = -0.5;
constexpr double DoorAimOffset = 0.38;
constexpr double DoorFocusSpeed = 5.0;
constexpr double ArrowFadeRange = 0.80;
constexpr double ArrowClickOpacity = 0.65;
constexpr double OutfitDuration = 0.40;
constexpr double OutfitSlide = 2.65;
constexpr double OutfitSway = 0.11;
constexpr double HangerPivot = 1.31;
constexpr double FullTurn = 6.283185307179586;
constexpr double WardrobeDuration = 0.85;
constexpr double FadeFraction = 0.25 / WardrobeDuration;
constexpr Colour Cream{247, 227, 185};
constexpr Colour Gold{223, 175, 99};
constexpr Colour Wood{138, 78, 48};
constexpr Colour Trim{172, 104, 61};
constexpr double DoorPanelLeft = 0.22;
constexpr double DoorPanelRight = 1.60;
constexpr double DoorPanelSurface = 0.14;
constexpr double NamePanelBottom = 0.73;
constexpr double NamePanelTop = 1.50;
constexpr double PowersPanelBottom = -1.46;
constexpr double PowersPanelTop = 0.35;
constexpr Colour DoorPanelColour{99, 56, 37};
constexpr Colour RightPanelColour{132, 74, 45};

void add_quad(Mesh& mesh, const std::array<Vec3, 4>& vertices, Colour colour)
{
    const int first = static_cast<int>(mesh.vertices.size());
    mesh.vertices.insert(mesh.vertices.end(), vertices.begin(), vertices.end());
    mesh.triangles.push_back({first, first + 1, first + 2});
    mesh.triangles.push_back({first, first + 2, first + 3});
    mesh.triangle_colours.insert(mesh.triangle_colours.end(), 2, colour);
}

Colour shade(Colour colour, double factor)
{
    return {static_cast<int>(colour.r * factor), static_cast<int>(colour.g * factor),
            static_cast<int>(colour.b * factor)};
}

void add_box(Mesh& mesh, Vec3 low, Vec3 high, Colour colour)
{
    const Vec3 a{low.x, low.y, low.z};
    const Vec3 b{low.x, high.y, low.z};
    const Vec3 c{high.x, high.y, low.z};
    const Vec3 d{high.x, low.y, low.z};
    const Vec3 e{low.x, low.y, high.z};
    const Vec3 f{low.x, high.y, high.z};
    const Vec3 g{high.x, high.y, high.z};
    const Vec3 h{high.x, low.y, high.z};
    add_quad(mesh, {a, b, c, d}, colour);
    add_quad(mesh, {h, g, f, e}, shade(colour, 0.80));
    add_quad(mesh, {e, f, b, a}, shade(colour, 0.72));
    add_quad(mesh, {d, c, g, h}, shade(colour, 0.84));
    add_quad(mesh, {b, f, g, c}, shade(colour, 1.18));
    add_quad(mesh, {e, a, d, h}, shade(colour, 0.64));
}

Mesh make_cabinet()
{
    Mesh mesh;
    add_box(mesh, {-1.94, -1.86, 0.03}, {-1.72, 1.91, 1.13}, Wood);
    add_box(mesh, {1.72, -1.86, 0.03}, {1.94, 1.91, 1.13}, Wood);
    add_box(mesh, {-1.72, -1.85, 0.96}, {1.72, 1.88, 1.13}, {65, 42, 34});
    for (int index = 0; index < 5; ++index) {
        const double x = -1.71 + index * 0.685;
        const Colour plank = index % 2 == 0 ? Colour{85, 53, 39} : Colour{92, 57, 41};
        add_box(mesh, {x, -1.85, 0.91}, {x + 0.666, 1.88, 0.96}, plank);
    }
    add_box(mesh, {-1.72, -1.77, 0.05}, {1.72, -1.65, 0.92}, {115, 69, 46});
    add_box(mesh, {-1.99, -1.97, -0.07}, {1.99, -1.77, 1.19}, Wood);
    add_box(mesh, {-2.02, -1.88, -0.13}, {2.02, -1.80, 1.20}, Trim);
    add_box(mesh, {-1.81, CabinetFloor, 0.02}, {-1.53, -1.96, 0.35}, Wood);
    add_box(mesh, {1.53, CabinetFloor, 0.02}, {1.81, -1.96, 0.35}, Wood);
    add_box(mesh, {-1.95, 1.78, 0.04}, {1.95, 2.01, 1.13}, Wood);
    add_box(mesh, {-2.04, 1.94, -0.09}, {2.04, 2.10, 1.19}, Trim);
    add_box(mesh, {-2.08, 2.07, -0.14}, {2.08, 2.14, 1.23}, Wood);
    add_box(mesh, {-1.72, 1.25, 0.43}, {1.72, 1.32, 0.52}, {153, 113, 70});
    return mesh;
}

Mesh make_wardrobe_shadow()
{
    Mesh mesh;
    constexpr double floor = CabinetFloor - 0.01;
    add_quad(mesh, {{{-2.36, floor, -0.58}, {-2.36, floor, 1.52},
                     {2.36, floor, 1.52}, {2.36, floor, -0.58}}}, {0, 0, 0, 0.42});
    return mesh;
}

Mesh make_door(bool left)
{
    Mesh mesh;
    const double low = left ? 0.02 : -1.80;
    const double high = left ? 1.80 : -0.02;
    add_box(mesh, {low, -1.73, -0.12}, {high, 1.77, 0.09}, Wood);
    add_box(mesh, {low + 0.12, -1.57, -0.17}, {high - 0.12, 1.61, -0.12}, Trim);
    add_box(mesh, {low + 0.21, -1.47, -0.19}, {high - 0.21, 1.51, -0.17}, {149, 86, 51});
    if (left) {
        add_box(mesh, {low + 0.13, 0.62, 0.09}, {high - 0.13, 1.61, 0.12}, Trim);
        add_box(mesh, {DoorPanelLeft, NamePanelBottom, 0.12},
                {DoorPanelRight, NamePanelTop, DoorPanelSurface}, DoorPanelColour);
        add_box(mesh, {low + 0.13, -1.57, 0.09}, {high - 0.13, 0.46, 0.12}, Trim);
        add_box(mesh, {DoorPanelLeft, PowersPanelBottom, 0.12},
                {DoorPanelRight, PowersPanelTop, DoorPanelSurface}, DoorPanelColour);
    } else {
        add_box(mesh, {low + 0.13, -1.57, 0.09}, {high - 0.13, 1.61, 0.12}, Trim);
        add_box(mesh, {low + 0.21, -1.46, 0.12}, {high - 0.21, 1.50, 0.14}, RightPanelColour);
    }

    const double handle = left ? high - 0.12 : low + 0.12;
    add_box(mesh, {handle - 0.05, -0.07, -0.26}, {handle + 0.05, 0.07, -0.12}, Gold);
    return mesh;
}

int text_width(std::string_view text, int scale)
{
    return (static_cast<int>(text.size()) * 6 - 1) * scale;
}

Mesh make_door_text(const CharacterDefinition& character)
{
    constexpr int name_height = 62;
    constexpr int powers_height = 144;
    Graphics::Texture texture;
    texture.width = 112;
    texture.height = name_height + powers_height;
    // The inside panel is the shaded back face of the wood mesh.
    const Colour background = shade(DoorPanelColour, 0.80);
    const uint32_t panel_colour = (static_cast<uint32_t>(background.r) << 24)
                                | (static_cast<uint32_t>(background.g) << 16)
                                | (static_cast<uint32_t>(background.b) << 8) | 0xffu;
    texture.rgba8.assign(texture.width * texture.height, panel_colour);
    const auto draw_line = [&](const char* text, int y, Colour colour, int scale) {
        Graphics::draw_texture_text(texture, (texture.width - text_width(text, scale)) / 2,
                                    y, text, colour, scale);
    };
    draw_line(character.name, (name_height - 14) / 2, Cream, 2);
    draw_line("POWERS", name_height + 44, Gold, 2);
    draw_line("PENDING", name_height + 65, Cream, 1);

    Mesh mesh;
    constexpr double surface = DoorPanelSurface + 0.004;
    const auto add_panel = [&](double bottom, double top, double uv_top, double uv_bottom) {
        // The right edge in door coordinates is the left edge viewed from inside.
        add_quad(mesh, {{{DoorPanelRight, bottom, surface}, {DoorPanelRight, top, surface},
                         {DoorPanelLeft, top, surface}, {DoorPanelLeft, bottom, surface}}}, background);
        mesh.uvs.insert(mesh.uvs.end(), {{0.0, uv_bottom}, {0.0, uv_top},
                                       {1.0, uv_top}, {1.0, uv_bottom}});
    };
    const double split = static_cast<double>(name_height) / texture.height;
    add_panel(NamePanelBottom, NamePanelTop, 0.0, split);
    add_panel(PowersPanelBottom, PowersPanelTop, split, 1.0);
    mesh.material.texture = Graphics::create_texture(std::move(texture));
    return mesh;
}

const Mesh& door_text_mesh(const ContentRegistry& content, std::size_t character)
{
    // The built-in roster and its presentation assets are shared across scene visits.
    static const auto meshes = [&content] {
        std::vector<Mesh> result;
        result.reserve(content.characters().size());
        for (const auto& definition : content.characters()) {
            result.push_back(make_door_text(definition));
        }
        return result;
    }();
    return meshes[character];
}

Mesh make_starter_preview()
{
    Graphics::Texture texture;
    texture.width = 112;
    texture.height = 240;
    const auto colour = shade(RightPanelColour, 0.80);
    const auto packed = [](Colour ink) {
        return (static_cast<uint32_t>(ink.r) << 24) | (static_cast<uint32_t>(ink.g) << 16)
               | (static_cast<uint32_t>(ink.b) << 8) | 0xffu;
    };
    texture.rgba8.assign(texture.width * texture.height, packed(colour));
    const auto paint = [&](int x, int y, int width, int height, Colour ink) {
        for (int row = y; row < y + height; ++row) {
            std::fill_n(texture.rgba8.begin() + row * texture.width + x, width, packed(ink));
        }
    };
    Graphics::draw_texture_text(texture, 23, 63, "STARTER PET", Cream);
    const auto pet = GameState::make_starter_pet();
    constexpr int tile_step = 42;
    constexpr int tile_face = 39;
    constexpr int base_y = 87;
    const int base_x = (texture.width - pet.grid.width * tile_step) / 2;
    const int body_width = (pet.grid.width - 1) * tile_step + tile_face;
    const int body_height = (pet.grid.height - 1) * tile_step + tile_face;
    paint(base_x - 3, base_y - 3, body_width + 6, body_height + 6, {128, 127, 108});
    paint(base_x - 1, base_y - 1, body_width + 2, body_height + 2, {57, 63, 54});
    for (int row = 0; row < pet.grid.height; ++row) {
        for (int column = 0; column < pet.grid.width; ++column) {
            const auto& tile = pet.grid.at({column, row});
            if (!tile) {
                continue;
            }
            const int x = base_x + column * tile_step;
            const int y = base_y + row * tile_step;
            paint(x, y, tile_face, tile_face, {29, 33, 31});
            for (std::size_t socket = 0; socket < tile->sockets.size(); ++socket) {
                if (tile->sockets[socket]) {
                    const int left = x + 6 + static_cast<int>(socket % 2) * 18;
                    const int top = y + 6 + static_cast<int>(socket / 2) * 18;
                    draw_resource_pixels(*tile->sockets[socket], [&](int px, int py, Colour ink) {
                        paint(left + px, top + py, 1, 1, ink);
                    });
                }
            }
        }
    }
    Mesh mesh;
    constexpr double surface = DoorPanelSurface + 0.004;
    add_quad(mesh, {{{-0.23, -1.46, surface}, {-0.23, 1.50, surface},
                     {-1.59, 1.50, surface}, {-1.59, -1.46, surface}}}, colour);
    mesh.uvs = {{0.0, 1.0}, {0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}};
    mesh.material.texture = Graphics::create_texture(std::move(texture));
    return mesh;
}

void add_rod(Mesh& mesh, Vec3 start, Vec3 end, double width, Colour colour)
{
    const double dx = end.x - start.x;
    const double dy = end.y - start.y;
    const double scale = width / (2.0 * std::hypot(dx, dy));
    const double x = dy * scale;
    const double y = -dx * scale;
    add_quad(mesh, {{{start.x + x, start.y + y, start.z},
                     {start.x - x, start.y - y, start.z},
                     {end.x - x, end.y - y, end.z},
                     {end.x + x, end.y + y, end.z}}}, colour);
}

Mesh make_outfit(Colour cloth, Colour accent)
{
    Mesh mesh;
    constexpr Colour hanger{181, 150, 113};
    constexpr double z = 0.34;
    add_rod(mesh, {-0.57, 0.58, z}, {0.0, 0.89, z}, 0.045, hanger);
    add_rod(mesh, {0.0, 0.89, z}, {0.57, 0.58, z}, 0.045, hanger);
    add_rod(mesh, {0.0, 0.88, z}, {0.0, 1.13, z}, 0.052, hanger);
    add_rod(mesh, {0.0, 1.13, z}, {-0.06, 1.23, z}, 0.052, hanger);
    add_rod(mesh, {-0.06, 1.23, z}, {-0.02, 1.31, z}, 0.052, hanger);
    add_rod(mesh, {-0.02, 1.31, z}, {0.09, 1.32, z}, 0.052, hanger);
    add_rod(mesh, {0.09, 1.32, z}, {0.14, 1.25, z}, 0.052, hanger);

    add_quad(mesh, {{{-0.44, -0.90, 0.29}, {-0.53, 0.58, 0.29},
                     {0.53, 0.58, 0.29}, {0.44, -0.90, 0.29}}}, cloth);
    add_quad(mesh, {{{-0.77, 0.04, 0.30}, {-0.96, 0.37, 0.30},
                     {-0.52, 0.59, 0.30}, {-0.46, 0.24, 0.30}}}, shade(cloth, 0.83));
    add_quad(mesh, {{{0.46, 0.24, 0.30}, {0.52, 0.59, 0.30},
                     {0.96, 0.37, 0.30}, {0.77, 0.04, 0.30}}}, shade(cloth, 0.89));
    add_quad(mesh, {{{-0.44, -0.90, 0.28}, {-0.52, 0.54, 0.28},
                     {-0.29, 0.46, 0.28}, {-0.25, -0.84, 0.28}}}, shade(cloth, 0.88));
    add_quad(mesh, {{{-0.44, -0.90, 0.27}, {-0.45, -0.80, 0.27},
                     {0.45, -0.80, 0.27}, {0.44, -0.90, 0.27}}}, shade(cloth, 0.72));
    add_quad(mesh, {{{-0.10, 0.42, 0.26}, {-0.25, 0.58, 0.26},
                     {0.25, 0.58, 0.26}, {0.10, 0.42, 0.26}}}, shade(cloth, 0.53));
    add_box(mesh, {0.18, 0.11, 0.24}, {0.34, 0.27, 0.28}, accent);
    return mesh;
}

const Mesh& outfit_mesh(CharacterId id)
{
    static const Mesh keeper = make_outfit({188, 69, 52}, {240, 181, 100});
    static const Mesh tinker = make_outfit({69, 126, 158}, {221, 187, 122});
    static const Mesh scout = make_outfit({112, 141, 77}, {233, 209, 131});
    switch (id) {
    case CharacterId::Tinker: return tinker;
    case CharacterId::Scout: return scout;
    case CharacterId::Keeper: return keeper;
    }
    return keeper;
}

std::size_t character_index(const SceneContext& context)
{
    const auto& characters = context.content->characters();
    if (context.game_state) {
        for (std::size_t index = 0; index < characters.size(); ++index) {
            if (characters[index].id == context.game_state->selected_character) {
                return index;
            }
        }
    }
    return 0;
}

void cycle_character(const SceneContext& context, int step)
{
    if (context.game_state && context.content) {
        const auto& characters = context.content->characters();
        const int count = static_cast<int>(characters.size());
        const int index = static_cast<int>(character_index(context));
        context.game_state->selected_character = characters[(index + count + step) % count].id;
    }
}

UiRect arrow_bounds(int width, int direction)
{
    return {width / 2 + 130 * direction - 21, 369, 42, 40};
}

bool pointer_over_arrow(int width, const SceneInput& input)
{
    for (const int direction : {-1, 1}) {
        const auto arrow = arrow_bounds(width, direction);
        if (input.mouse_x >= arrow.x && input.mouse_x < arrow.x + arrow.width &&
            input.mouse_y >= arrow.y && input.mouse_y < arrow.y + arrow.height) {
            return true;
        }
    }
    return false;
}

double arrow_opacity(double focus)
{
    const double visible = 1.0 - std::clamp(std::abs(focus) / ArrowFadeRange, 0.0, 1.0);
    return visible * visible * (3.0 - 2.0 * visible);
}

Graphics::Transform door_transform(int side, double openness)
{
    return {{side * Hinge, WardrobePosition.y, WardrobePosition.z},
            {0.0, -side * DoorSwing * openness, 0.0}};
}

bool over_door(Vec3 camera, Vec3 ray, int side)
{
    const auto pose = door_transform(side, 1.0);
    const double sine = std::sin(pose.rotation.y);
    const double cosine = std::cos(pose.rotation.y);
    const double facing = ray.x * sine + ray.z * cosine;
    if (std::abs(facing) < 0.0001) {
        return false;
    }
    const double distance = ((pose.position.x - camera.x) * sine +
                             (pose.position.z - camera.z) * cosine + DoorPanelSurface) / facing;
    const double x = camera.x + distance * ray.x - pose.position.x;
    const double y = camera.y + distance * ray.y - pose.position.y;
    const double z = camera.z + distance * ray.z - pose.position.z;
    const double across = -side * (x * cosine - z * sine);
    return distance > 0.0 && across >= 0.02 && across <= 1.80 && y >= -1.73 && y <= 1.77;
}

int door_under_cursor(const SceneInput& input, int width, int height, int previous)
{
    if (input.mouse_x < 0 || input.mouse_x >= width || input.mouse_y < 0 || input.mouse_y >= height) {
        return 0;
    }
    const auto camera = Graphics::camera_position();
    const auto ray = Graphics::camera_ray_direction(input.mouse_x, height - 1 - input.mouse_y);
    const double yaw = Graphics::camera_rotation().y;
    const double sine = std::sin(yaw);
    const double cosine = std::cos(yaw);
    const Vec3 neutral_ray{ray.x * cosine - ray.z * sine, ray.y, ray.x * sine + ray.z * cosine};
    const auto hits = [&](int side) {
        return over_door(camera, ray, side) || over_door({0.0, 0.0, CameraTravel}, neutral_ray, side);
    };
    // Keep the neutral hover area while the camera shifts the panel on screen.
    if (previous && hits(previous)) {
        return previous;
    }
    for (const int side : {-1, 1}) {
        if (hits(side)) {
            return side;
        }
    }
    return 0;
}

Graphics::Transform hanger_transform(double slide, double sway)
{
    const double at_rail_end = std::clamp((std::abs(slide) - 1.30) / (OutfitSlide - 1.30), 0.0, 1.0);
    const double scale = 1.0 - 0.38 * at_rail_end;
    const Vec3 position{slide + HangerPivot * scale * std::sin(sway),
                        WardrobePosition.y + HangerPivot * (1.0 - scale * std::cos(sway)),
                        WardrobePosition.z + 0.40 * at_rail_end};
    return {position, {0.0, 0.0, sway}, {scale, scale, scale}};
}

void draw_centered_text(int x, int y, const char* text, Colour colour, int scale)
{
    const int width = text_width(text, scale);
    Graphics::draw_ui_text(x - width / 2, y, text, colour, scale);
}

void draw_background(int width, int height)
{
    for (int y = 0; y < height; ++y) {
        const int light = 11 - 11 * std::abs(y - height / 2) / (height / 2);
        Graphics::draw_ui_rect(0, y, width, 1, {24 + light, 34 + light, 33 + light});
    }
}

} // namespace

CharacterSelectScene::CharacterSelectScene()
    : SharedSceneHelpers("CHARACTER SELECT", "fade-black", "fade-black")
{
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    add_button("<", arrow_bounds(width, -1), std::nullopt, SceneAction::None,
               [](const SceneContext& context) { cycle_character(context, -1); });
    add_button(">", arrow_bounds(width, 1), std::nullopt, SceneAction::None,
               [](const SceneContext& context) { cycle_character(context, 1); });
    add_button("BACK", {46, 53, 126, 49}, SceneId::Title);
    add_button("START RUN", {width - 239, 53, 193, 49}, SceneId::Craft,
               SceneAction::None, [](const SceneContext& context) {
                   if (context.game_state) {
                       context.game_state->start_new_run();
                   }
               });
}

void CharacterSelectScene::enter(const SceneContext& context)
{
    SharedSceneHelpers::enter(context);
    Graphics::reset_camera();
    displayed_outfit = context.content ? character_index(context) : 0;
    incoming_outfit = displayed_outfit;
    outfit_progress = 1.0;
    hovered_door = 0;
    door_focus = 0.0;
    rendered_openness = rendered_outfit_progress = -1.0;
    static const Mesh cabinet_mesh = make_cabinet();
    static const Mesh shadow = make_wardrobe_shadow();
    static const Mesh left = make_door(true);
    static const Mesh right = make_door(false);
    static const Mesh preview = make_starter_preview();
    render_list.clear();
    render_list.submit(shadow, {WardrobePosition});
    render_list.submit(cabinet_mesh, {WardrobePosition});
    const Graphics::Transform left_hinge{{-Hinge, WardrobePosition.y, WardrobePosition.z}};
    left_door = render_list.submit(left, left_hinge);
    left_door_text.reset();
    if (context.content) {
        left_door_text = render_list.submit(door_text_mesh(*context.content, character_index(context)),
                                           left_hinge);
    }
    const Graphics::Transform right_hinge{{Hinge, WardrobePosition.y, WardrobePosition.z}};
    right_door = render_list.submit(right, right_hinge);
    right_door_preview = render_list.submit(preview, right_hinge);
    outfit = render_list.submit(outfit_mesh(CharacterId::Keeper), {WardrobePosition});
    departing_outfit = render_list.submit(outfit_mesh(CharacterId::Keeper), {{50.0, 0.0, 9.2}});
}

void CharacterSelectScene::leave()
{
    Graphics::reset_camera();
    SharedSceneHelpers::leave();
}

SceneOutput CharacterSelectScene::update(const SceneInput& input)
{
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    const bool over_arrow = pointer_over_arrow(width, input);
    hovered_door = over_arrow && arrow_opacity(door_focus) >= ArrowClickOpacity
        ? 0 : door_under_cursor(input, width, height, hovered_door);
    const double remaining_focus = hovered_door - door_focus;
    const double focus_step = DoorFocusSpeed * input.delta_time;
    door_focus += std::clamp(remaining_focus, -focus_step, focus_step);

    const auto& context = scene_context();
    const auto previous = context.content ? character_index(context) : 0;
    auto button_input = input;
    if (over_arrow && arrow_opacity(door_focus) < ArrowClickOpacity) {
        button_input.mouse_x = -1;
    }
    const auto output = SharedSceneHelpers::update(button_input);
    if (context.content) {
        const auto selected = character_index(context);
        if (output.next_scene) {
            displayed_outfit = incoming_outfit = selected;
            outfit_progress = 1.0;
            rendered_outfit_progress = -1.0;
            return output;
        }
        if (selected != previous) {
            requested_direction = selected == (previous + 1) % context.content->characters().size() ? 1 : -1;
        }
        if (outfit_progress < 1.0) {
            outfit_progress = std::min(1.0, outfit_progress + input.delta_time / OutfitDuration);
            if (outfit_progress == 1.0) {
                displayed_outfit = incoming_outfit;
            }
        }
        if (outfit_progress == 1.0 && selected != displayed_outfit) {
            incoming_outfit = selected;
            outfit_direction = requested_direction;
            outfit_progress = 0.0;
        }
    }
    return output;
}

void CharacterSelectScene::render()
{
    render_wardrobe(1.0);
}

double CharacterSelectScene::transition_duration(SceneTransitionPhase) const
{
    return WardrobeDuration;
}

void CharacterSelectScene::render_transition(SceneTransitionPhase phase, double progress)
{
    const bool entering = phase == SceneTransitionPhase::Entry;
    const double open = entering ? progress : 1.0 - progress;
    render_wardrobe(open * open * (3.0 - 2.0 * open));
    const double fade = entering ? progress / FadeFraction
                                 : (progress - (1.0 - FadeFraction)) / FadeFraction;
    draw_transition_overlay(phase, std::clamp(fade, 0.0, 1.0));
}

void CharacterSelectScene::render_wardrobe(double openness)
{
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    const double focus = door_focus * openness;
    draw_background(width, height);

    if (openness != rendered_openness || focus != rendered_focus) {
        const double camera_x = -DoorCameraOffset * focus;
        const double camera_z = CameraTravel * openness - DoorCameraPullback * std::abs(focus);
        const double yaw = std::atan2(DoorAimOffset * focus - camera_x, WardrobePosition.z - camera_z);
        Graphics::reset_camera();
        Graphics::move_camera({camera_x, 0.0, camera_z}, 1.0);
        Graphics::rotate_camera({0.0, yaw, 0.0});
        rendered_focus = focus;
    }
    if (openness != rendered_openness) {
        const auto left = door_transform(-1, openness);
        render_list.set_transform(left_door, left);
        if (left_door_text) {
            render_list.set_transform(*left_door_text, left);
        }
        const auto right = door_transform(1, openness);
        render_list.set_transform(right_door, right);
        render_list.set_transform(right_door_preview, right);
        rendered_openness = openness;
    }

    const auto& context = scene_context();
    if (context.content) {
        const auto& characters = context.content->characters();
        render_list.set_mesh(outfit, outfit_mesh(characters[incoming_outfit].id));
        if (outfit_progress < 1.0) {
            render_list.set_mesh(departing_outfit, outfit_mesh(characters[displayed_outfit].id));
        }
        if (left_door_text) {
            const auto name = outfit_progress < 0.5 ? displayed_outfit : incoming_outfit;
            render_list.set_mesh(*left_door_text, door_text_mesh(*context.content, name));
        }
    }
    if (outfit_progress < 1.0 || rendered_outfit_progress != outfit_progress) {
        const double t = outfit_progress;
        const double slide = OutfitSlide * outfit_direction;
        const double eased = t * t * (3.0 - 2.0 * t);
        const double sway = OutfitSway * outfit_direction * std::sin(FullTurn * t) * (1.0 - t);
        render_list.set_transform(outfit, hanger_transform(slide * (1.0 - eased), sway));
        if (t < 1.0) {
            render_list.set_transform(departing_outfit, hanger_transform(-slide * eased, sway));
        } else {
            render_list.set_position(departing_outfit, {50.0, 0.0, 9.2});
        }
        rendered_outfit_progress = t;
    }
    Graphics::render(render_list);

    draw_centered_text(width / 2, height - 60, scene_title(), Cream, 4);
    Graphics::draw_ui_rect(width / 2 - 48, height - 75, 96, 2, Gold);
    Graphics::draw_ui_rect(46, 123, width - 92, 1, {84, 92, 76});
    if (openness >= 1.0) {
        draw_buttons();
    }
}

void CharacterSelectScene::draw_button(const char* label, const UiRect& bounds, ButtonState state) const
{
    const bool arrow = label[0] == '<' || label[0] == '>';
    const double opacity = arrow ? arrow_opacity(door_focus) : 1.0;
    if (opacity == 0.0) {
        return;
    }
    const bool primary = label[0] == 'S';
    const int centre_x = bounds.x + bounds.width / 2;
    const int centre_y = bounds.y + bounds.height / 2;
    Colour fill = primary ? Colour{121, 78, 48} : Colour{39, 50, 45};
    if (state == ButtonState::Hovered) {
        fill = primary ? Colour{158, 101, 57} : Colour{63, 76, 65};
    } else if (state == ButtonState::Pressed) {
        fill = primary ? Colour{99, 60, 37} : Colour{29, 38, 35};
    }
    Colour edge = Gold;
    edge.a = fill.a = opacity;
    Graphics::draw_ui_rect(bounds.x, bounds.y, bounds.width, 1, edge);
    Graphics::draw_ui_rect(bounds.x, bounds.y + bounds.height - 1, bounds.width, 1, edge);
    Graphics::draw_ui_rect(bounds.x, bounds.y + 1, 1, bounds.height - 2, edge);
    Graphics::draw_ui_rect(bounds.x + bounds.width - 1, bounds.y + 1, 1, bounds.height - 2, edge);
    Graphics::draw_ui_rect(bounds.x + 1, bounds.y + 1, bounds.width - 2, bounds.height - 2, fill);
    if (arrow) {
        const int direction = label[0] == '<' ? -1 : 1;
        for (int row = -8; row <= 8; ++row) {
            Graphics::draw_ui_rect(centre_x + direction * (4 - std::abs(row)) - 2,
                                   centre_y + row, 4, 1, edge);
        }
    } else {
        draw_centered_text(centre_x, centre_y - 10, label, Cream, 3);
    }
}

} // namespace Rogu
