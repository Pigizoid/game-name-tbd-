#pragma once

#include "shared_scene_helpers.h"

namespace Rogu {

class MainMenuScene final : public SharedSceneHelpers
{
public:
    MainMenuScene();
    void render() override;
};

} // namespace Rogu
