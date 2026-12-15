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
    double border_time = 0.0;
    double step_time = 0.0;
    double pop_time_left = 0.0;
    double result_time = 0.0;
    std::size_t speed = 2;
    std::optional<std::size_t> pressed_speed;
    int mouse_x = -1;
    int mouse_y = -1;
    std::optional<std::size_t> hovered_enemy;
    std::optional<std::size_t> pressed_enemy;
    std::optional<std::size_t> inspected_enemy;
    bool close_pressed = false;
};

} // namespace Rogu
