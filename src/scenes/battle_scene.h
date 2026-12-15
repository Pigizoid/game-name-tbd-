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
    struct FormationMotion
    {
        double start = 0.0;
        double target = 0.0;
        double progress = 1.0;

        double offset() const { return start + (target - start) * progress; }
        void shift(std::size_t slots, bool animate);
    };

    struct PopBurst
    {
        Graphics::Vec2 origin;
        UiRect body;
        Graphics::Colour colour;
        double time_left;
    };

    struct StatChange
    {
        int x;
        int y;
        int amount;
        int scale;
        double time_left;
    };

    double border_time = 0.0;
    double step_progress = 0.0;
    double pop_time_left = 0.0;
    double pop_fade_duration = 1.0;
    std::vector<PopBurst> bursts;
    std::vector<StatChange> stat_changes;
    std::optional<std::size_t> flash_target;
    std::optional<UiRect> defeated_flash;
    double flash_time_left = 0.0;
    std::array<FormationMotion, 2> formations;
    double result_time = 0.0;
    std::size_t speed = 0;
    std::size_t fast_pops = 0;
    std::optional<std::size_t> pressed_speed;
    bool started = false;
    bool fight_pressed = false;
    int mouse_x = -1;
    int mouse_y = -1;
    std::optional<std::size_t> hovered_actor;
    std::optional<std::size_t> pressed_actor;
    std::optional<std::size_t> inspected_actor;
    bool close_pressed = false;
};

} // namespace Rogu
