#pragma once

#include "shared_scene_helpers.h"

namespace Rogu {

class BattleRouteScene final : public SharedSceneHelpers
{
public:
    BattleRouteScene();
    void enter(const SceneContext& context) override;
    SceneOutput update(const SceneInput& input) override;
    void render() override;

private:
    std::size_t selected = 0;
    std::size_t inspected_enemy = 0;
    int hovered = -1;
    int pressed = -1;
    int mouse_x = -1;
    int mouse_y = -1;
    double border_time = 0.0;
};

} // namespace Rogu
