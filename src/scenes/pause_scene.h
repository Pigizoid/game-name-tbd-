#pragma once

#include "test_cube_scene.h"

namespace Rogu {

class PauseScene final : public Scene
{
public:
    void enter(const SceneContext& context) override;
    void leave() override;
    SceneOutput update(const SceneInput& input) override;
    void render() override;

private:
    TestCubeScene cube_scene;
    int hovered_control = 0;
    bool pressed_control = false;
    bool mouse_is_down = false;
};

} // namespace Rogu
