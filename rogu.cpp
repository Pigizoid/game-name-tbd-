#include "rogu_graphics.h"

#include <chrono>
#include <iostream>
#include <vector>
#include <cmath>

//NOTE: Compile with g++ -O3 -DNDEBUG -std=c++17 rogu.cpp rogu_graphics.cpp -o rogu.exe -lgdi32 -luser32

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
        {0, 1, 2}, {0, 2, 3},
        {4, 6, 5}, {4, 7, 6},
        {0, 4, 5}, {0, 5, 1},
        {3, 2, 6}, {3, 6, 7},
        {1, 5, 6}, {1, 6, 2},
        {0, 3, 7}, {0, 7, 4}
    }
};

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

    // 50 x 20 cubes across each of 20 depth layers = 20,000 instances.
    // The increasing depth gives the renderer a chance to collapse distant
    // geometry into point clusters.
    constexpr int cubes_x = 50;
    constexpr int cubes_y = 20;
    constexpr int depth_layers = 20;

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
    if (input.key_down(Graphics::Key::W)) {
        player.z += player.speed * Graphics::delta_time();
    }

    if (input.key_down(Graphics::Key::S)) {
        player.z -= player.speed * Graphics::delta_time();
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

int main()
{
    if (!Graphics::init()) {
        return 1;
    }

    build_benchmark_scene();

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
