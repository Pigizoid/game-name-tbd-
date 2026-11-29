#include "rogu_graphics.h"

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
}


void render_game()
{
    Graphics::RenderList render_list;

    Graphics::Transform cube_transform;
    cube_transform.position = {player.x, player.y, player.z + 5.0};
    render_list.submit(cube_mesh, cube_transform);

    Graphics::render(render_list);
}


// -------------------------
// MAIN
// -------------------------

int main()
{
    if (!Graphics::init()) {
        return 1;
    }

    bool running = true;

    while (running)
    {
        Graphics::poll_events();

        if (Graphics::should_close()) {
            running = false;
            break;
        }

        handle_inputs(Graphics::get_input());

        update_game();

        Graphics::begin_frame();

        render_game();

        Graphics::present();
    }

    Graphics::shutdown();

    return 0;
}
