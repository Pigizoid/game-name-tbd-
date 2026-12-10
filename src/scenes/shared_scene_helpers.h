#pragma once

#include "../presentation/scene.h"

#include <optional>
#include <string>
#include <vector>

namespace Rogu {

struct ButtonDefinition
{
    const char* label;
    std::optional<SceneId> destination;
    SceneAction action = SceneAction::None;
};

class SharedSceneHelpers : public Scene
{
public:
    SharedSceneHelpers(const char* scene_title,
                       std::vector<ButtonDefinition> scene_buttons);

    void enter(const SceneContext& context) override;
    void leave() override;
    SceneOutput update(const SceneInput& input) override;
    void render() override;

protected:
    virtual void on_button_activated(int index);

    const char* scene_title() const { return title; }
    SceneContext& scene_context() { return context; }

private:
    bool inside(int x, int y, int button_index) const;

    const char* title;
    std::vector<ButtonDefinition> buttons;
    SceneContext context;
    int hovered_button = -1;
    int pressed_button = -1;
    bool mouse_is_down = false;
    int last_debug_hover = -2;
    bool last_debug_mouse_down = false;
    int last_debug_mouse_x = 0;
    int last_debug_mouse_y = 0;
};

} // namespace Rogu
