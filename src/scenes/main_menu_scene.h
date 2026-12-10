#pragma once

#include "shared_scene_helpers.h"

namespace Rogu {

class MainMenuScene final : public SharedSceneHelpers
{
public:
    MainMenuScene();

protected:
    void on_button_activated(int index) override;
};

} // namespace Rogu
