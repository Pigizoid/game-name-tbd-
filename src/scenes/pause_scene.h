#pragma once

#include "test_cube_scene.h"
#include "shared_scene_helpers.h"

namespace Rogu {

class PauseScene final : public SharedSceneHelpers
{
public:
    PauseScene();
    void enter(const SceneContext& context) override;
    void leave() override;
    SceneOutput update(const SceneInput& input) override;
    void render() override;

private:
    TestCubeScene cube_scene;
};

} // namespace Rogu
