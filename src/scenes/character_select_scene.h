#pragma once

#include "shared_scene_helpers.h"

namespace Rogu {

class CharacterSelectScene final : public SharedSceneHelpers
{
public:
    CharacterSelectScene();
    void render() override;
};

} // namespace Rogu
