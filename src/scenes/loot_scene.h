#pragma once

#include "shared_scene_helpers.h"

namespace Rogu {

class LootScene final : public SharedSceneHelpers
{
public:
    LootScene();
    void enter(const SceneContext& context) override;
    SceneOutput update(const SceneInput& input) override;
    void render() override;

private:
    void draw_button(const char* label, const UiRect& bounds, ButtonState state) const override;
    bool revealing() const { return reveal_time < reveal_end; }

    std::vector<double> reward_reveal_times;
    double reveal_time = 0.0;
    double reveal_end = 0.0;
    bool reveal_all_pressed = false;
    int mouse_x = -1;
    int mouse_y = -1;
};

} // namespace Rogu
