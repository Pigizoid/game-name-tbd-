#pragma once

#include "shared_scene_helpers.h"

namespace Rogu {

class MainMenuScene final : public SharedSceneHelpers
{
public:
    MainMenuScene();
    void enter(const SceneContext& context) override;
    SceneOutput update(const SceneInput& input) override;
    void render() override;

private:
    struct Layout
    {
        UiRect viewport;
        UiRect title;
        UiRect shadow;
        UiRect play;
        UiRect unlocks;
        UiRect settings;
        UiRect quit;
    };

    static Layout make_layout();

    const Layout layout;
    Graphics::RenderList render_list;
    Graphics::InstanceId tile_piece = 0;
    double spin_angle = 0.0;
};

} // namespace Rogu
