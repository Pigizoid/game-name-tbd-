#pragma once

#include "shared_scene_helpers.h"

namespace Rogu {

class EventScene final : public SharedSceneHelpers
{
public:
    EventScene();
    void render() override;
};

} // namespace Rogu
