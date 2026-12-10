#pragma once

#include "../presentation/scene.h"

#include <optional>
#include <vector>

namespace Rogu {

struct ButtonDefinition
{
    const char* label;
    std::optional<SceneId> destination;
    SceneAction action = SceneAction::None;
    int x = 260;
    int y = 520;
    int width = 280;
    int height = 60;
};

class SharedSceneHelpers : public Scene
{
public:
    SharedSceneHelpers(const char* scene_title,
                       std::vector<ButtonDefinition> scene_buttons);

    void enter(const SceneContext& context) override;
    void leave() override;
    SceneOutput update(const SceneInput& input) override;

protected:
    virtual void on_button_activated(int index);

    const char* scene_title() const { return title; }
    SceneContext& scene_context() { return context; }
    const std::vector<ButtonDefinition>& scene_buttons() const { return buttons; }
    int hovered_button() const { return hovered_button_index; }
    int pressed_button() const { return pressed_button_index; }
    bool mouse_is_down() const { return mouse_down; }

private:
    bool inside(int x, int y, int button_index) const;

    const char* title;
    std::vector<ButtonDefinition> buttons;
    SceneContext context;
    int hovered_button_index = -1;
    int pressed_button_index = -1;
    bool mouse_down = false;
};

} // namespace Rogu
