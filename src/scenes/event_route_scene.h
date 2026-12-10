#pragma once

#include "shared_scene_helpers.h"

namespace Rogu {

class EventRouteScene final : public SharedSceneHelpers
{
public:
    EventRouteScene();
    void render() override;
};

} // namespace Rogu
