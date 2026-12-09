#pragma once

#include "../presentation/scene.h"

namespace Rogu {

class TitleScene final : public Scene
{
public:
    void enter(const SceneContext& context) override;
    void leave() override;
    SceneOutput update(const SceneInput& input) override;
    void render() override;

private:
    SceneContext context;
    Graphics::RenderList render_list;
    int hovered_control = 0;
    int pressed_control = 0;
    bool mouse_is_down = false;
    int last_debug_hover = -1;
    bool last_debug_mouse_down = false;
    int last_debug_mouse_x = 0;
    int last_debug_mouse_y = 0;
};

} // namespace Rogu
