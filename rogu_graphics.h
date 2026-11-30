#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace Graphics {

    // Public input names. The implementation may use any keyboard system
    // internally; game code only sees these game-facing names.
    enum class Key {
        W,
        A,
        S,
        D,
        Escape
    };

    struct Vec3 {
        double x = 0.0;
        double y = 0.0;
        double z = 0.0;
    };

    struct Colour {
        int r = 255;
        int g = 255;
        int b = 255;
        double a = 1.0;
    };

    struct Mesh {
        std::vector<Vec3> vertices;
        std::vector<std::array<int, 3>> triangles;
        Colour colour;
        uint64_t revision = 0;
    };

    struct Transform {
        Vec3 position;
        // Euler rotation in radians, applied X then Y then Z.
        Vec3 rotation;
        Vec3 scale{1.0, 1.0, 1.0};
    };

    struct RenderItem {
        const Mesh* mesh = nullptr;
        Transform transform;
        uint64_t revision = 0;
    };

    using InstanceId = uint64_t;

    class RenderList {
    public:
        void clear();
        InstanceId submit(const Mesh& mesh, const Transform& transform);
        bool set_position(InstanceId instance, Vec3 position);
        bool set_rotation(InstanceId instance, Vec3 rotation);
        bool set_scale(InstanceId instance, Vec3 scale);
        bool set_transform(InstanceId instance, const Transform& transform);

    private:
        friend void render(const RenderList& render_list);
        std::vector<RenderItem> items;
        uint64_t revision = 0;
    };

    using MeshId = uint64_t;

    MeshId mesh_id(const Mesh& mesh);
    void mark_mesh_changed(Mesh& mesh);

    struct Input {
        bool key_down(Key key) const;

    private:
        friend const Input& get_input();
        const void* implementation_state = nullptr;
    };

    bool init();
    void poll_events();

    bool should_close();

    const Input& get_input();

    double delta_time();

    void begin_frame();
    void render(const RenderList& render_list);
    void present();

    void shutdown();

}
