#include "rogu_graphics.h"

#include <chrono>
#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdlib>

//NOTE: Compile with g++ -O3 -DNDEBUG -std=c++17 rogu.cpp rogu_graphics.cpp -o rogu.exe -lgdi32 -luser32 -lole32 -lwindowscodecs
//PRF: Compile with g++ -O3 -DNDEBUG -DENABLE_RASTER_PROFILING=1 -std=c++17 rogu.cpp rogu_graphics.cpp -o rogu_profile.exe -lgdi32 -luser32 -lole32 -lwindowscodecs
//BENCH: Run rogu.exe --benchmark [frames] for a fixed-scene median/p95 render benchmark.
//      Run rogu.exe --benchmark-dynamic [frames] to animate the existing 10% test set.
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

Graphics::RenderList benchmark_render_list;
std::vector<Graphics::InstanceId> benchmark_instance_ids;
std::vector<Graphics::Transform> benchmark_base_transforms;
double benchmark_animation_time = 0.0;

void build_benchmark_scene()
{
    const std::array<Graphics::Colour, 8> colours = {{
        {255, 64, 64}, {64, 255, 64}, {64, 128, 255}, {255, 220, 64},
        {220, 64, 255}, {64, 240, 220}, {255, 128, 64}, {190, 190, 190}
    }};

    for (size_t i = 0; i < benchmark_cube_meshes.size(); ++i) {
        benchmark_cube_meshes[i] = cube_mesh;
        benchmark_cube_meshes[i].colour = colours[i];
    }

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
            }
        }
    }
}


// -------------------------
// GAME LOGIC
// -------------------------

void handle_inputs(const Graphics::Input& input)
{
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


void update_game()
{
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
    Graphics::render(benchmark_render_list);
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

    build_benchmark_scene();

    if (argc >= 2 && (std::string(argv[1]) == "--benchmark" ||
                      std::string(argv[1]) == "--benchmark-dynamic")) {
        int frame_count = 600;
        if (argc >= 3) {
            frame_count = std::max(1, std::atoi(argv[2]));
        }
        const int result = run_benchmark(frame_count,
            std::string(argv[1]) == "--benchmark-dynamic");
        Graphics::shutdown();
        return result;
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
