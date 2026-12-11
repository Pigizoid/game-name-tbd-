#include "../rogu_graphics.h"

#include <chrono>
#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <limits>
#include <cstdlib>
#include <string>

// Build from the repository root with MinGW g++.
// g++ -O3 -DNDEBUG -std=c++17 tests/rogu_tests.cpp rogu_graphics.cpp -o rogu_tests.exe -lgdi32 -luser32 -lole32 -luuid -lwindowscodecs
// g++ -O3 -DNDEBUG -DENABLE_RASTER_PROFILING=1 -std=c++17 tests/rogu_tests.cpp rogu_graphics.cpp -o rogu_tests_profile.exe -lgdi32 -luser32 -lole32 -luuid -lwindowscodecs
// Run .\rogu_tests.exe --seam-benchmark to check for cracks in a tessellated quad.
// Run .\rogu_tests.exe --benchmark [frames] for a fixed-scene median/p95 render benchmark.
// Run .\rogu_tests.exe --benchmark-dynamic [frames] to animate the existing 10% test set.
// Run .\rogu_tests.exe --benchmark-terrain [frames] for the terrain benchmark.
// Run .\rogu_tests.exe --terrain for an interactive terrain scene.
// -------------------------
// GAME STATE
// -------------------------

struct Player {
    double x = 0;
    double y = 0;
    double z = 0;

    double speed = 5.0;
};

Player player;

Graphics::Mesh cube_mesh = {
    {
        {-0.5, -0.5, -0.5}, { 0.5, -0.5, -0.5},
        { 0.5,  0.5, -0.5}, {-0.5,  0.5, -0.5},
        {-0.5, -0.5,  0.5}, { 0.5, -0.5,  0.5},
        { 0.5,  0.5,  0.5}, {-0.5,  0.5,  0.5}
    },
    {
        {0, 2, 1}, {0, 3, 2},
        {4, 5, 6}, {4, 6, 7},
        {0, 5, 4}, {0, 1, 5},
        {3, 6, 2}, {3, 7, 6},
        {1, 6, 5}, {1, 2, 6},
        {0, 7, 3}, {0, 4, 7}
    }
};

Graphics::Mesh uv_test_mesh;
Graphics::TextureId uv_test_texture = Graphics::InvalidTexture;
Graphics::Mesh uv_seam_test_mesh;
Graphics::TextureId uv_seam_test_texture = Graphics::InvalidTexture;

std::array<Graphics::Mesh, 8> benchmark_cube_meshes;
Graphics::Mesh benchmark_white_cube_mesh;

Graphics::RenderList benchmark_render_list;
Graphics::RenderList title_render_list;
Graphics::RenderList terrain_benchmark_render_list;
Graphics::Mesh terrain_benchmark_mesh;
Graphics::Mesh game_test_cube_mesh;
std::vector<Graphics::InstanceId> benchmark_instance_ids;
std::vector<Graphics::Transform> benchmark_base_transforms;
std::vector<size_t> benchmark_mesh_indices;
double benchmark_animation_time = 0.0;
size_t hovered_benchmark_index = SIZE_MAX;
bool terrain_benchmark_mode = false;

enum class AppScene {
    Title,
    TestCube
};

AppScene app_scene = AppScene::Title;

Graphics::Mesh seam_test_mesh;

double terrain_gradient(int ix, int iz)
{
    // A cheap deterministic gradient lookup keeps the terrain benchmark
    // reproducible without pulling in a random-number implementation.
    uint32_t hash = static_cast<uint32_t>(ix) * 0x45d9f3bu;
    hash ^= static_cast<uint32_t>(iz) * 0x119de1f3u;
    hash ^= hash >> 16;
    hash *= 0x45d9f3bu;
    hash ^= hash >> 16;
    return (hash / 4294967296.0) * 6.28318530717958647692;
}

double terrain_perlin(double x, double z)
{
    const int x0 = static_cast<int>(std::floor(x));
    const int z0 = static_cast<int>(std::floor(z));
    const double tx = x - x0;
    const double tz = z - z0;
    const auto fade = [](double value) {
        return value * value * value * (value * (value * 6.0 - 15.0) + 10.0);
    };
    const auto dot = [](double dx, double dz, double gx, double gz) {
        return dx * gx + dz * gz;
    };
    const double a = terrain_gradient(x0, z0);
    const double b = terrain_gradient(x0 + 1, z0);
    const double c = terrain_gradient(x0, z0 + 1);
    const double d = terrain_gradient(x0 + 1, z0 + 1);
    const double ax = std::cos(a * 3.14159265358979323846);
    const double az = std::sin(a * 3.14159265358979323846);
    const double bx = std::cos(b * 3.14159265358979323846);
    const double bz = std::sin(b * 3.14159265358979323846);
    const double cx = std::cos(c * 3.14159265358979323846);
    const double cz = std::sin(c * 3.14159265358979323846);
    const double dx = std::cos(d * 3.14159265358979323846);
    const double dz = std::sin(d * 3.14159265358979323846);
    const double u = fade(tx);
    const double v = fade(tz);
    const double top = (1.0 - u) * dot(tx, tz, ax, az) +
                       u * dot(tx - 1.0, tz, bx, bz);
    const double bottom = (1.0 - u) * dot(tx, tz - 1.0, cx, cz) +
                          u * dot(tx - 1.0, tz - 1.0, dx, dz);
    return (1.0 - v) * top + v * bottom;
}

double terrain_height(double x, double z)
{
    // Broad rolling terrain plus a smaller octave for visible topology.
    return terrain_perlin(x * 0.055, z * 0.055) * 8.0 +
           terrain_perlin(x * 0.13 + 17.0, z * 0.13 - 9.0) * 2.5;
}

void build_terrain_benchmark_scene()
{
    constexpr int cells_x = 346;
    constexpr int cells_z = 346;
    constexpr double spacing = 0.5;
    constexpr double start_z = 8.0;
    terrain_benchmark_mesh = {};
    terrain_benchmark_mesh.vertices.reserve(static_cast<size_t>(cells_x + 1) * (cells_z + 1));
    terrain_benchmark_mesh.triangles.reserve(static_cast<size_t>(cells_x) * cells_z * 2);
    terrain_benchmark_mesh.triangle_colours.reserve(static_cast<size_t>(cells_x) * cells_z * 2);
    terrain_benchmark_mesh.colour = {92, 150, 76, 1.0};
    terrain_benchmark_mesh.material.base_colour = terrain_benchmark_mesh.colour;

    double minimum_height = std::numeric_limits<double>::max();
    double maximum_height = std::numeric_limits<double>::lowest();
    for (int z = 0; z <= cells_z; ++z) {
        for (int x = 0; x <= cells_x; ++x) {
            const double world_x = (x - cells_x * 0.5) * spacing;
            const double world_z = start_z + z * spacing;
            const double height = terrain_height(world_x, world_z);
            minimum_height = std::min(minimum_height, height);
            maximum_height = std::max(maximum_height, height);
            terrain_benchmark_mesh.vertices.push_back({world_x, height, world_z});
        }
    }
    const int row_width = cells_x + 1;
    for (int z = 0; z < cells_z; ++z) {
        for (int x = 0; x < cells_x; ++x) {
            const int a = z * row_width + x;
            const int b = a + 1;
            const int c = a + row_width;
            const int d = c + 1;
            // Both triangles face upward; the shared vertices make this a
            // connected terrain surface rather than many independent meshes.
            terrain_benchmark_mesh.triangles.push_back({a, c, b});
            terrain_benchmark_mesh.triangles.push_back({b, c, d});
            const double first_height = (terrain_benchmark_mesh.vertices[a].y +
                                         terrain_benchmark_mesh.vertices[b].y +
                                         terrain_benchmark_mesh.vertices[c].y) / 3.0;
            const double second_height = (terrain_benchmark_mesh.vertices[b].y +
                                          terrain_benchmark_mesh.vertices[c].y +
                                          terrain_benchmark_mesh.vertices[d].y) / 3.0;
            const double height_range = std::max(maximum_height - minimum_height, 1e-9);
            const auto height_colour = [&](double height) {
                const int value = static_cast<int>(std::round(
                    std::clamp((height - minimum_height) / height_range, 0.0, 1.0) * 255.0));
                return Graphics::Colour{value, value, value, 1.0};
            };
            terrain_benchmark_mesh.triangle_colours.push_back(height_colour(first_height));
            terrain_benchmark_mesh.triangle_colours.push_back(height_colour(second_height));
        }
    }

    terrain_benchmark_render_list.submit(terrain_benchmark_mesh, {});
    std::cout << "terrain-benchmark: grid=" << cells_x + 1 << "x" << cells_z + 1
              << " vertices=" << terrain_benchmark_mesh.vertices.size()
              << " triangles=" << terrain_benchmark_mesh.triangles.size() << "\n";
}

void initialize_cube_palette()
{
    const std::array<Graphics::Colour, 8> colours = {{
        {255, 64, 64}, {64, 255, 64}, {64, 128, 255}, {255, 220, 64},
        {220, 64, 255}, {64, 240, 220}, {255, 128, 64}, {190, 190, 190}
    }};

    for (size_t i = 0; i < benchmark_cube_meshes.size(); ++i) {
        benchmark_cube_meshes[i] = cube_mesh;
        benchmark_cube_meshes[i].colour = colours[i];
        benchmark_cube_meshes[i].material.base_colour = colours[i];
    }
    benchmark_white_cube_mesh = cube_mesh;
    benchmark_white_cube_mesh.colour = {255, 255, 255, 1.0};
    benchmark_white_cube_mesh.material.base_colour = benchmark_white_cube_mesh.colour;
}

void build_benchmark_scene()
{
    if (terrain_benchmark_mode) {
        build_terrain_benchmark_scene();
        return;
    }
    initialize_cube_palette();

    // A single foreground cube keeps UV inspection separate from the large
    // flat-colour benchmark scene.
    Graphics::Texture checker;
    checker.width = 8;
    checker.height = 8;
    checker.rgba8.resize(64);
    for (int y = 0; y < checker.height; ++y) {
        for (int x = 0; x < checker.width; ++x) {
            const bool even = ((x + y) & 1) == 0;
            checker.rgba8[static_cast<size_t>(y * checker.width + x)] =
                even ? 0xF5F5F5FFu : 0x183050FFu;
        }
    }
    uv_test_texture = Graphics::load_texture("brick.jpg");
    if (uv_test_texture == Graphics::InvalidTexture) {
        uv_test_texture = Graphics::create_texture(std::move(checker));
    }

    uv_test_mesh = cube_mesh;
    uv_test_mesh.colour = {255, 255, 255, 1.0};
    uv_test_mesh.uvs = {
        {0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0},
        {0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}
    };
    uv_test_mesh.material.texture = uv_test_texture;
    uv_test_mesh.material.base_colour = uv_test_mesh.colour;
    Graphics::Transform uv_test_transform;
    uv_test_transform.position = {0.0, 0.0, 4.0};
    uv_test_transform.scale = {1.5, 1.5, 1.5};
    benchmark_render_list.submit(uv_test_mesh, uv_test_transform);

    // A seam-correct version gives every cube face its own four UV corners.
    // The original eight-position cube cannot represent those UV seams.
    Graphics::Texture quadrant;
    quadrant.width = 8;
    quadrant.height = 8;
    quadrant.rgba8.resize(64);
    for (int y = 0; y < quadrant.height; ++y) {
        for (int x = 0; x < quadrant.width; ++x) {
            const bool right = x >= quadrant.width / 2;
            const bool bottom = y >= quadrant.height / 2;
            uint32_t colour = 0xFFFFFFFFu;
            if (!right && !bottom) colour = 0xE83E3EFF;
            if ( right && !bottom) colour = 0x3E7BE8FF;
            if (!right &&  bottom) colour = 0x38B764FF;
            if ( right &&  bottom) colour = 0xE8C23EFF;
            quadrant.rgba8[static_cast<size_t>(y * quadrant.width + x)] = colour;
        }
    }
    uv_seam_test_texture = Graphics::create_texture(std::move(quadrant));

    uv_seam_test_mesh.colour = {255, 255, 255, 1.0};
    uv_seam_test_mesh.material.texture = uv_seam_test_texture;
    uv_seam_test_mesh.material.base_colour = uv_seam_test_mesh.colour;
    const auto add_quad = [](Graphics::Mesh& mesh,
                             const std::array<Graphics::Vec3, 4>& corners,
                             bool reverse_winding) {
        const int base = static_cast<int>(mesh.vertices.size());
        mesh.vertices.insert(mesh.vertices.end(), corners.begin(), corners.end());
        mesh.uvs.insert(mesh.uvs.end(), {
            {0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}
        });
        if (reverse_winding) {
            mesh.triangles.push_back({base, base + 2, base + 1});
            mesh.triangles.push_back({base, base + 3, base + 2});
        } else {
            mesh.triangles.push_back({base, base + 1, base + 2});
            mesh.triangles.push_back({base, base + 2, base + 3});
        }
    };

    const std::array<Graphics::Vec3, 8> cube_corners = {{
        {-0.5, -0.5, -0.5}, { 0.5, -0.5, -0.5},
        { 0.5,  0.5, -0.5}, {-0.5,  0.5, -0.5},
        {-0.5, -0.5,  0.5}, { 0.5, -0.5,  0.5},
        { 0.5,  0.5,  0.5}, {-0.5,  0.5,  0.5}
    }};
    add_quad(uv_seam_test_mesh, {cube_corners[0], cube_corners[1], cube_corners[2], cube_corners[3]}, true);
    add_quad(uv_seam_test_mesh, {cube_corners[4], cube_corners[5], cube_corners[6], cube_corners[7]}, false);
    add_quad(uv_seam_test_mesh, {cube_corners[0], cube_corners[4], cube_corners[5], cube_corners[1]}, true);
    add_quad(uv_seam_test_mesh, {cube_corners[3], cube_corners[2], cube_corners[6], cube_corners[7]}, true);
    add_quad(uv_seam_test_mesh, {cube_corners[1], cube_corners[5], cube_corners[6], cube_corners[2]}, true);
    add_quad(uv_seam_test_mesh, {cube_corners[0], cube_corners[3], cube_corners[7], cube_corners[4]}, true);

    // Keep the original checker diagnostic, but use seam-correct geometry for
    // it as well. Only the texture differs between the two test cubes.
    uv_test_mesh = uv_seam_test_mesh;
    uv_test_mesh.material.texture = uv_test_texture;
    uv_test_mesh.material.base_colour = uv_test_mesh.colour;

    Graphics::Transform uv_seam_transform;
    uv_seam_transform.position = {3.0, 0.0, 4.0};
    uv_seam_transform.scale = {1.5, 1.5, 1.5};
    benchmark_render_list.submit(uv_seam_test_mesh, uv_seam_transform);

    // 50 x 20 cubes across each of 20 depth layers = 20,000 instances.
    // The increasing depth gives the renderer a chance to collapse distant
    // geometry into point clusters.
    constexpr int cubes_x = 50;
    constexpr int cubes_y = 20;
    constexpr int depth_layers = 50;

    for (int depth = 0; depth < depth_layers; ++depth) {
        for (int y = 0; y < cubes_y; ++y) {
            for (int x = 0; x < cubes_x; ++x) {
                Graphics::Transform transform;
                transform.position = {
                    (x - (cubes_x - 1) * 0.5) * 2.5,
                    (y - (cubes_y - 1) * 0.5) * 2.5,
                    8.0 + depth * 4.0
                };
                const size_t colour_index =
                    static_cast<size_t>((x + y + depth) % benchmark_cube_meshes.size());
                benchmark_instance_ids.push_back(
                    benchmark_render_list.submit(benchmark_cube_meshes[colour_index], transform));
                benchmark_base_transforms.push_back(transform);
                benchmark_mesh_indices.push_back(colour_index);
            }
        }
    }
}

void build_game_scene()
{
    benchmark_render_list.clear();
    initialize_cube_palette();
    Graphics::reset_camera();

    // Draw a 50 x 50 x 20 grid alongside the foreground test cube.
    for (int i = 0; i < 50; ++i) {
        for (int j = 0; j < 50; ++j) {
            for (int k = 0; k < 20; ++k) {
                Graphics::Transform transform;
                transform.position = {
                    (i - 25) * 2.5,
                    (j - 25) * 2.5,
                    8.0 + k * 4.0
                };
                const auto colour_index = (i + j + k) % benchmark_cube_meshes.size();
                benchmark_instance_ids.push_back(
                    benchmark_render_list.submit(benchmark_cube_meshes[colour_index], transform));
                benchmark_base_transforms.push_back(transform);
                benchmark_mesh_indices.push_back(colour_index);
            }
        }
    }
    game_test_cube_mesh = cube_mesh;
    game_test_cube_mesh.colour = {80, 180, 255, 1.0};
    game_test_cube_mesh.material.base_colour = game_test_cube_mesh.colour;

    Graphics::Transform transform;
    transform.position = {0.0, 0.0, 5.0};
    transform.scale = {1.75, 1.75, 1.75};
    benchmark_render_list.submit(game_test_cube_mesh, transform);
}

Graphics::Transform current_benchmark_transform(size_t index)
{
    Graphics::Transform transform = benchmark_base_transforms[index];
    if ((index % 10) == 0) {
        const double phase = static_cast<double>(index % 97) * 0.071;
        transform.position.x += 0.12 * std::sin(benchmark_animation_time * 0.7 + phase);
        transform.position.y += 0.08 * std::cos(benchmark_animation_time * 0.9 + phase * 1.3);
        transform.rotation.y = benchmark_animation_time * 0.18 + phase * 0.05;
        transform.rotation.x = 0.04 * std::sin(benchmark_animation_time * 0.5 + phase);
    }
    return transform;
}

void update_hover_diagnostic()
{
    int mouse_x = 0;
    int mouse_y = 0;
    Graphics::cursor_position(mouse_x, mouse_y);
    const Graphics::Vec3 origin = Graphics::camera_position();
    const Graphics::Vec3 direction = Graphics::camera_ray_direction(mouse_x, mouse_y);

    size_t closest_index = SIZE_MAX;
    double closest_distance = std::numeric_limits<double>::max();
    for (size_t i = 0; i < benchmark_instance_ids.size(); ++i) {
        const Graphics::Transform transform = current_benchmark_transform(i);
        const Graphics::Vec3 centre = transform.position;
        const double radius = 0.8660254037844386 * std::max({
            std::abs(transform.scale.x),
            std::abs(transform.scale.y),
            std::abs(transform.scale.z)});
        const Graphics::Vec3 offset{
            centre.x - origin.x, centre.y - origin.y, centre.z - origin.z};
        const double along_ray = offset.x * direction.x +
                                 offset.y * direction.y +
                                 offset.z * direction.z;
        if (along_ray <= 0.0) {
            continue;
        }
        const double distance_squared =
            offset.x * offset.x + offset.y * offset.y + offset.z * offset.z -
            along_ray * along_ray;
        if (distance_squared <= radius * radius && along_ray < closest_distance) {
            closest_distance = along_ray;
            closest_index = i;
        }
    }

    if (closest_index != hovered_benchmark_index) {
        if (hovered_benchmark_index != SIZE_MAX) {
            benchmark_render_list.set_mesh(
                benchmark_instance_ids[hovered_benchmark_index],
                benchmark_cube_meshes[benchmark_mesh_indices[hovered_benchmark_index]]);
        }
        if (closest_index != SIZE_MAX) {
            benchmark_render_list.set_mesh(
                benchmark_instance_ids[closest_index], benchmark_white_cube_mesh);
        }
        hovered_benchmark_index = closest_index;
    }

    static auto last_report = std::chrono::steady_clock::now();
    const auto now = std::chrono::steady_clock::now();
    if (now - last_report >= std::chrono::milliseconds(250)) {
        const Graphics::Vec3 camera = Graphics::camera_position();
        const Graphics::Vec3 camera_rotation = Graphics::camera_rotation();
        std::cout << "camera=(" << camera.x << ", " << camera.y << ", "
                  << camera.z << ") rotation=(" << camera_rotation.x << ", "
                  << camera_rotation.y << ", " << camera_rotation.z << ")";
        if (closest_index != SIZE_MAX) {
            const Graphics::Transform transform = current_benchmark_transform(closest_index);
            std::cout << " white_cube=(" << transform.position.x << ", "
                      << transform.position.y << ", " << transform.position.z
                      << ") rotation=(" << transform.rotation.x << ", "
                      << transform.rotation.y << ", " << transform.rotation.z
                      << ")";
        } else {
            std::cout << " white_cube=(none)";
        }
        std::cout << " mouse=(" << mouse_x << ", " << mouse_y << ")\n";
        last_report = now;
    }
}

int run_seam_benchmark()
{
    // A large, single-colour quad ensures every expected pixel is covered.
    // Its two triangles share one diagonal edge, which is where raster seams
    // appear if the scanline fill convention disagrees between triangles.
    seam_test_mesh.vertices = {
        {-1.0, -1.0, 0.0}, {1.0, -1.0, 0.0},
        {1.0, 1.0, 0.0}, {-1.0, 1.0, 0.0}};
    seam_test_mesh.triangles = {{0, 2, 1}, {0, 3, 2}};
    seam_test_mesh.colour = {64, 255, 64, 1.0};
    seam_test_mesh.material.base_colour = seam_test_mesh.colour;

    Graphics::RenderList seam_render_list;
    Graphics::set_debug_ui_enabled(false);
    const Graphics::InstanceId instance = seam_render_list.submit(
        seam_test_mesh,
        Graphics::Transform{{0.0, 0.0, 4.0}, {0.0, 0.0, 0.0}, {100.0, 100.0, 1.0}});
    constexpr uint32_t expected_colour = 0x0040ff40u;
    uint64_t worst_non_quad_pixels = 0;
    int worst_step = 0;
    double worst_pitch = 0.0;
    double worst_yaw = 0.0;

    constexpr int object_angle_steps = 6;
    constexpr int camera_angle_steps = 3;
    constexpr double full_turn = 6.28318530717958647692;
    for (int pitch_index = 0; pitch_index < camera_angle_steps; ++pitch_index) {
        const double pitch = pitch_index * (0.5 / (camera_angle_steps - 1));
        for (int yaw_index = pitch_index; yaw_index < camera_angle_steps; ++yaw_index) {
            const double yaw = yaw_index * (0.5 / (camera_angle_steps - 1));
            Graphics::reset_camera();
            Graphics::rotate_camera({pitch, yaw, 0.0});

            for (int step = 0; step < object_angle_steps; ++step) {
                Graphics::Transform transform{
                    {0.0, 0.0, 4.0},
                    {0.0, 0.0, (full_turn * 0.25) * step / object_angle_steps},
                    {100.0, 100.0, 1.0}};
                seam_render_list.set_transform(instance, transform);
                Graphics::begin_frame();
                Graphics::render(seam_render_list);
                const uint64_t non_quad_pixels =
                    Graphics::framebuffer_count_not_colour(expected_colour);
                if (non_quad_pixels > worst_non_quad_pixels) {
                    worst_non_quad_pixels = non_quad_pixels;
                    worst_step = step;
                    worst_pitch = pitch;
                    worst_yaw = yaw;
                }
            }
        }
    }

    Graphics::reset_camera();
    Graphics::rotate_camera({worst_pitch, worst_yaw, 0.0});
    Graphics::Transform worst_transform{
        {0.0, 0.0, 4.0},
        {0.0, 0.0, (full_turn * 0.25) * worst_step / object_angle_steps},
        {100.0, 100.0, 1.0}};
    seam_render_list.set_transform(instance, worst_transform);
    Graphics::begin_frame();
    Graphics::render(seam_render_list);
    const bool image_saved = Graphics::framebuffer_save_bmp(
        "seam_benchmark_worst.bmp");

    Graphics::set_debug_ui_enabled(true);

    std::cout << "seam-benchmark: worst_non_quad_pixels="
              << worst_non_quad_pixels
              << " angle_step=" << worst_step
              << " camera_pitch=" << worst_pitch
              << " camera_yaw=" << worst_yaw
              << " image=" << (image_saved ? "seam_benchmark_worst.bmp" : "save_failed")
              << "\n";
    return worst_non_quad_pixels == 0 ? 0 : 1;
}


// -------------------------
// GAME LOGIC
// -------------------------

void handle_inputs(const Graphics::Input& input)
{
    if (app_scene != AppScene::TestCube) {
        return;
    }

    const double dt = Graphics::delta_time();
    const double move_step = player.speed * dt;
    const double rotate_step = 1.8 * dt;

    if (input.key_down(Graphics::Key::W)) {
        Graphics::move_camera({0.0, 0.0, 1.0}, move_step);
    }
    if (input.key_down(Graphics::Key::S)) {
        Graphics::move_camera({0.0, 0.0, -1.0}, move_step);
    }
    if (input.key_down(Graphics::Key::A)) {
        Graphics::move_camera({-1.0, 0.0, 0.0}, move_step);
    }
    if (input.key_down(Graphics::Key::D)) {
        Graphics::move_camera({1.0, 0.0, 0.0}, move_step);
    }
    if (input.key_down(Graphics::Key::Z)) {
        Graphics::move_camera({0.0, 1.0, 0.0}, move_step);
    }
    if (input.key_down(Graphics::Key::X)) {
        Graphics::move_camera({0.0, -1.0, 0.0}, move_step);
    }

    if (input.key_down(Graphics::Key::U)) {
        Graphics::rotate_camera({rotate_step, 0.0, 0.0});
    }
    if (input.key_down(Graphics::Key::J)) {
        Graphics::rotate_camera({-rotate_step, 0.0, 0.0});
    }
    if (input.key_down(Graphics::Key::H)) {
        Graphics::rotate_camera({0.0, -rotate_step, 0.0});
    }
    if (input.key_down(Graphics::Key::K)) {
        Graphics::rotate_camera({0.0, rotate_step, 0.0});
    }
    if (input.key_down(Graphics::Key::Y)) {
        Graphics::rotate_camera({0.0, 0.0, -rotate_step});
    }
    if (input.key_down(Graphics::Key::I)) {
        Graphics::rotate_camera({0.0, 0.0, rotate_step});
    }
}

bool point_inside_button(int x, int y, int button_x, int button_y,
                         int button_width, int button_height)
{
    return x >= button_x && x < button_x + button_width &&
           y >= button_y && y < button_y + button_height;
}

void logical_mouse_position(int& x, int& y)
{
    Graphics::cursor_position(x, y);
    int screen_width = 0;
    int screen_height = 0;
    Graphics::screen_size(screen_width, screen_height);
    (void)screen_width;
    y = screen_height - 1 - y;
}

void update_title_scene()
{
    if (!Graphics::mouse_button_pressed(Graphics::MouseButton::Left)) {
        return;
    }

    int mouse_x = 0;
    int mouse_y = 0;
    logical_mouse_position(mouse_x, mouse_y);

    constexpr int button_x = 300;
    constexpr int button_width = 200;
    constexpr int button_height = 70;
    if (point_inside_button(mouse_x, mouse_y, button_x, 420,
                            button_width, button_height)) {
        app_scene = AppScene::TestCube;
        build_game_scene();
    }
}

void render_title_scene()
{
    int screen_width = 0;
    int screen_height = 0;
    Graphics::screen_size(screen_width, screen_height);

    Graphics::render(title_render_list);
    Graphics::draw_ui_rect(0, 0, screen_width, screen_height, {22, 27, 45, 1.0});
    Graphics::draw_ui_text(286, 620, "ROGU", {240, 245, 255, 1.0}, 8);

    int mouse_x = 0;
    int mouse_y = 0;
    logical_mouse_position(mouse_x, mouse_y);
    constexpr int button_x = 300;
    constexpr int button_width = 200;
    constexpr int button_height = 70;
    const bool play_hovered = point_inside_button(mouse_x, mouse_y, button_x, 420,
                                                   button_width, button_height);
    const bool settings_hovered = point_inside_button(mouse_x, mouse_y, button_x, 320,
                                                      button_width, button_height);

    Graphics::draw_ui_rect(button_x, 420, button_width, button_height,
                           play_hovered ? Graphics::Colour{90, 170, 235, 1.0}
                                        : Graphics::Colour{55, 105, 165, 1.0});
    Graphics::draw_ui_rect(button_x, 320, button_width, button_height,
                           settings_hovered ? Graphics::Colour{90, 170, 235, 1.0}
                                            : Graphics::Colour{55, 105, 165, 1.0});
    Graphics::draw_ui_text(366, 445, "PLAY", {255, 255, 255, 1.0}, 4);
    Graphics::draw_ui_text(330, 345, "SETTINGS", {255, 255, 255, 1.0}, 4);
}


void update_game()
{
    if (app_scene == AppScene::Title) {
        update_title_scene();
        return;
    }

    // Physics
    // Collision detection
    // Enemy AI
    // Player updates
    // Game rules

    benchmark_animation_time += Graphics::delta_time();
    for (size_t i = 0; i < benchmark_instance_ids.size(); ++i) {
        // Mixed-scene benchmark: only one in ten instances is dynamic.
        if ((i % 10) != 0) {
            continue;
        }
        const double phase = static_cast<double>(i % 97) * 0.071;
        Graphics::Transform transform = benchmark_base_transforms[i];
        transform.position.x += 0.12 * std::sin(benchmark_animation_time * 0.7 + phase);
        transform.position.y += 0.08 * std::cos(benchmark_animation_time * 0.9 + phase * 1.3);
        transform.rotation.y = benchmark_animation_time * 0.18 + phase * 0.05;
        transform.rotation.x = 0.04 * std::sin(benchmark_animation_time * 0.5 + phase);
        benchmark_render_list.set_transform(benchmark_instance_ids[i], transform);
    }
}


void render_game()
{
    if (app_scene == AppScene::Title) {
        render_title_scene();
        return;
    }

    Graphics::render(terrain_benchmark_mode
        ? terrain_benchmark_render_list : benchmark_render_list);
}


// -------------------------
// MAIN
// -------------------------

int run_benchmark(int frame_count, bool animate)
{
    constexpr int warmup_frames = 60;
    using Clock = std::chrono::steady_clock;
    std::vector<double> render_ms;
    render_ms.reserve(static_cast<size_t>(frame_count));
    std::vector<uint64_t> hashes;
    hashes.reserve(5);

    for (int frame = 0; frame < warmup_frames + frame_count; ++frame) {
        Graphics::poll_events();
        if (Graphics::should_close()) {
            return 1;
        }

        if (animate) {
            update_game();
        }
        Graphics::begin_frame();
        const auto render_start = Clock::now();
        render_game();
        const auto render_end = Clock::now();
        Graphics::present();

        if (frame >= warmup_frames) {
            render_ms.push_back(std::chrono::duration<double, std::milli>(
                render_end - render_start).count());
            if (hashes.size() < 5) {
                hashes.push_back(Graphics::framebuffer_hash());
            }
        }
    }

    std::sort(render_ms.begin(), render_ms.end());
    const size_t median_index = render_ms.size() / 2;
    const size_t p95_index = (render_ms.size() * 95 + 99) / 100 - 1;
    std::cout << "benchmark: frames=" << render_ms.size()
              << " median_render=" << render_ms[median_index] << " ms"
              << " p95_render=" << render_ms[p95_index] << " ms\n";
    std::cout << "benchmark: golden_hashes=";
    for (size_t i = 0; i < hashes.size(); ++i) {
        if (i != 0) std::cout << "/";
        std::cout << std::hex << hashes[i] << std::dec;
    }
    std::cout << "\n";
    return 0;
}

int main(int argc, char** argv)
{
    if (!Graphics::init()) {
        return 1;
    }

    terrain_benchmark_mode = argc >= 2 &&
        (std::string(argv[1]) == "--benchmark-terrain" ||
         std::string(argv[1]) == "--terrain");
    if (argc >= 2 && (std::string(argv[1]) == "--benchmark" ||
                      std::string(argv[1]) == "--benchmark-terrain" ||
                      std::string(argv[1]) == "--benchmark-dynamic")) {
        build_benchmark_scene();
        int frame_count = 600;
        if (argc >= 3) {
            frame_count = std::max(1, std::atoi(argv[2]));
        }
        const int result = run_benchmark(frame_count,
            std::string(argv[1]) == "--benchmark-dynamic");
        Graphics::shutdown();
        return result;
    }

    if (argc >= 2 && std::string(argv[1]) == "--seam-benchmark") {
        build_benchmark_scene();
        const int result = run_seam_benchmark();
        Graphics::shutdown();
        return result;
    }

    if (terrain_benchmark_mode) {
        // Preserve the existing interactive terrain diagnostic while the
        // default application now starts at the title screen.
        app_scene = AppScene::TestCube;
        build_benchmark_scene();
    } else {
        build_game_scene();
    }

    bool running = true;
    using Clock = std::chrono::high_resolution_clock;
    auto timing_start = Clock::now();
    double poll_total_ms = 0.0;
    double render_total_ms = 0.0;
    double present_total_ms = 0.0;
    int timing_frames = 0;

    while (running)
    {
        auto frame_start = Clock::now();
        Graphics::poll_events();
        auto after_poll = Clock::now();

        if (Graphics::should_close()) {
            running = false;
            break;
        }

        handle_inputs(Graphics::get_input());

        update_game();
        //update_hover_diagnostic();

        Graphics::begin_frame();

        render_game();
        auto after_render = Clock::now();

        Graphics::present();
        auto after_present = Clock::now();

        poll_total_ms += std::chrono::duration<double, std::milli>(after_poll - frame_start).count();
        render_total_ms += std::chrono::duration<double, std::milli>(after_render - after_poll).count();
        present_total_ms += std::chrono::duration<double, std::milli>(after_present - after_render).count();
        ++timing_frames;

        double timing_elapsed = std::chrono::duration<double>(after_present - timing_start).count();
        if (timing_elapsed >= 1.0) {
            // std::cout << "timing: frames=" << timing_frames
            //           << " poll=" << poll_total_ms / timing_frames << " ms"
            //           << " render=" << render_total_ms / timing_frames << " ms"
            //           << " present=" << present_total_ms / timing_frames << " ms\n";
            timing_start = after_present;
            poll_total_ms = 0.0;
            render_total_ms = 0.0;
            present_total_ms = 0.0;
            timing_frames = 0;
        }
    }

    Graphics::shutdown();

    return 0;
}
