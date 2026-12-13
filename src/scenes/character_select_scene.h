#pragma once

#include "shared_scene_helpers.h"

namespace Rogu {

class CharacterSelectScene final : public SharedSceneHelpers
{
public:
    CharacterSelectScene();
    void enter(const SceneContext& context) override;
    void leave() override;
    void render() override;
    double transition_duration(SceneTransitionPhase phase) const override;
    void render_transition(SceneTransitionPhase phase, double progress) override;

private:
    void render_wardrobe(double openness);
    void draw_button(const char* label, const UiRect& bounds, ButtonState state) const override;

    Graphics::RenderList render_list;
    Graphics::InstanceId left_door = 0;
    Graphics::InstanceId right_door = 0;
    Graphics::InstanceId right_door_preview = 0;
    std::optional<Graphics::InstanceId> left_door_text;
    Graphics::InstanceId outfit = 0;
};

} // namespace Rogu
