#pragma once

#include "shared_scene_helpers.h"

namespace Rogu {

class EventScene final : public SharedSceneHelpers
{
public:
    EventScene();
    SceneOutput update(const SceneInput& input) override;
    void render() override;
};

} // namespace Rogu
