#pragma once

#include "shared_scene_helpers.h"

namespace Rogu {

class LootScene final : public SharedSceneHelpers
{
public:
    LootScene();
    SceneOutput update(const SceneInput& input) override;
    void render() override;

private:
    int mouse_x = -1;
    int mouse_y = -1;
};

} // namespace Rogu
