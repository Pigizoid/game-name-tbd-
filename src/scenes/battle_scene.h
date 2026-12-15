#pragma once

#include "shared_scene_helpers.h"

namespace Rogu {

class BattleScene final : public SharedSceneHelpers
{
public:
    BattleScene();
    void enter(const SceneContext& context) override;
    SceneOutput update(const SceneInput& input) override;
    void render() override;

private:
    struct PopBurst
    {
        Graphics::Vec2 origin;
        UiRect body;
        Graphics::Colour colour;
        double time_left;
    };

    double border_time = 0.0;
    double step_progress = 0.0;
    double pop_time_left = 0.0;
    double pop_fade_duration = 1.0;
    std::vector<PopBurst> bursts;
    std::optional<std::size_t> flash_target;
    double flash_time_left = 0.0;
    double result_time = 0.0;
    std::size_t speed = 2;
    std::size_t fast_pops = 0;
    std::optional<std::size_t> pressed_speed;
    int mouse_x = -1;
    int mouse_y = -1;
    std::optional<std::size_t> hovered_enemy;
    std::optional<std::size_t> pressed_enemy;
    std::optional<std::size_t> inspected_enemy;
    bool close_pressed = false;
};

} // namespace Rogu
