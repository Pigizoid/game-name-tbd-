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


// -------------------------
// GAME LOGIC
// -------------------------

void handle_inputs(const Graphics::Input& input)
{
    if (input.keyDown(Button::W)) {
        player.z += player.speed * Graphics::delta_time();
    }

    if (input.keyDown(Button::S)) {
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
    // Tell graphics what to draw.

    // Graphics::draw_cube(...);
    // Graphics::draw_point(...);
    // Graphics::draw_triangle(...);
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
