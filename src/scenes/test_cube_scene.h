#pragma once

#include "../presentation/scene.h"

namespace Rogu {

class TestCubeScene final : public Scene
{
public:
    void enter(const SceneContext& context) override;
    void leave() override;
    SceneOutput update(const SceneInput& input) override;
    void render() override;

private:
    Graphics::Mesh cube_mesh;
    Graphics::RenderList render_list;
};

} // namespace Rogu
