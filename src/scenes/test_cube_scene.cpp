#include "test_cube_scene.h"

namespace Rogu {

void TestCubeScene::enter(const SceneContext&)
{
    cube_mesh.vertices = {
        {-0.5, -0.5, -0.5}, { 0.5, -0.5, -0.5},
        { 0.5,  0.5, -0.5}, {-0.5,  0.5, -0.5},
        {-0.5, -0.5,  0.5}, { 0.5, -0.5,  0.5},
        { 0.5,  0.5,  0.5}, {-0.5,  0.5,  0.5}
    };
    cube_mesh.triangles = {
        {0, 2, 1}, {0, 3, 2}, {4, 5, 6}, {4, 6, 7},
        {0, 5, 4}, {0, 1, 5}, {3, 6, 2}, {3, 7, 6},
        {1, 6, 5}, {1, 2, 6}, {0, 7, 3}, {0, 4, 7}
    };
    cube_mesh.colour = {80, 180, 255, 1.0};
    cube_mesh.material.base_colour = cube_mesh.colour;

    render_list.clear();
    Graphics::reset_camera();
    Graphics::Transform transform;
    transform.position = {0.0, 0.0, 5.0};
    transform.scale = {1.75, 1.75, 1.75};
    render_list.submit(cube_mesh, transform);
}

void TestCubeScene::leave()
{
}

SceneOutput TestCubeScene::update(const SceneInput& input)
{
    const double move_step = 5.0 * input.delta_time;
    const double rotate_step = 1.8 * input.delta_time;

    if (input.key_down(SceneKey::W)) Graphics::move_camera({0.0, 0.0, 1.0}, move_step);
    if (input.key_down(SceneKey::S)) Graphics::move_camera({0.0, 0.0, -1.0}, move_step);
    if (input.key_down(SceneKey::A)) Graphics::move_camera({-1.0, 0.0, 0.0}, move_step);
    if (input.key_down(SceneKey::D)) Graphics::move_camera({1.0, 0.0, 0.0}, move_step);
    if (input.key_down(SceneKey::Z)) Graphics::move_camera({0.0, 1.0, 0.0}, move_step);
    if (input.key_down(SceneKey::X)) Graphics::move_camera({0.0, -1.0, 0.0}, move_step);
    if (input.key_down(SceneKey::U)) Graphics::rotate_camera({rotate_step, 0.0, 0.0});
    if (input.key_down(SceneKey::J)) Graphics::rotate_camera({-rotate_step, 0.0, 0.0});
    if (input.key_down(SceneKey::H)) Graphics::rotate_camera({0.0, -rotate_step, 0.0});
    if (input.key_down(SceneKey::K)) Graphics::rotate_camera({0.0, rotate_step, 0.0});
    if (input.key_down(SceneKey::Y)) Graphics::rotate_camera({0.0, 0.0, -rotate_step});
    if (input.key_down(SceneKey::I)) Graphics::rotate_camera({0.0, 0.0, rotate_step});

    return {};
}

void TestCubeScene::render()
{
    Graphics::render(render_list);
}

} // namespace Rogu
