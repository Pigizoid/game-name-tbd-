#pragma once

#include "../presentation/scene.h"

namespace Rogu {

class TitleScene final : public Scene
{
public:
    void enter(const SceneContext& context) override;
    void leave() override;
    SceneOutput update(const SceneInput& input) override;
    void render() override;

private:
    SceneContext context;
    Graphics::RenderList render_list;
    int hovered_control = 0;
};

} // namespace Rogu
