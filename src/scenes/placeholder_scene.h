#pragma once

#include "../presentation/scene.h"

#include <string>
#include <vector>

namespace Rogu {

struct PlaceholderButton
{
    const char* label;
    SceneId destination;
    SceneAction action = SceneAction::None;
};

class PlaceholderScene final : public Scene
{
public:
    PlaceholderScene(SceneId id, const char* title,
                     std::vector<PlaceholderButton> buttons);

    void enter(const SceneContext& context) override;
    void leave() override;
    SceneOutput update(const SceneInput& input) override;
    void render() override;

private:
    bool inside(int x, int y, int button_index) const;

    SceneId id;
    const char* title;
    std::vector<PlaceholderButton> buttons;
    int hovered_button = -1;
    int pressed_button = -1;
    bool mouse_is_down = false;
    int last_debug_hover = -2;
    bool last_debug_mouse_down = false;
    int last_debug_mouse_x = 0;
    int last_debug_mouse_y = 0;
};

} // namespace Rogu
