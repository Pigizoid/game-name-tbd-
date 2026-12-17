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
        Z,
        X,
        U,
        H,
        J,
        K,
        Y,
        I,
        P,
        Escape
    };

    enum class MouseButton {
        Left,
        Right
    };

    struct Vec3 {
        double x = 0.0;
        double y = 0.0;
        double z = 0.0;
    };

    struct Vec2 {
        double x = 0.0;
        double y = 0.0;
    };

    struct Colour {
        int r = 255;
        int g = 255;
        int b = 255;
        double a = 1.0;
    };

    using TextureId = uint64_t;
    constexpr TextureId InvalidTexture = 0;

    enum class BlendMode {
        Opaque,
        AlphaTest,
        Blend
    };

    enum class TextureAddressMode {
        Clamp,
        Repeat
    };

    struct Material {
        Colour base_colour;
        TextureId texture = InvalidTexture;
        BlendMode blend = BlendMode::Opaque;
        bool depth_write = true;
        TextureAddressMode address_u = TextureAddressMode::Clamp;
        TextureAddressMode address_v = TextureAddressMode::Clamp;
    };

    // Texture storage is kept in renderer-native RGBA8 form. Loading and
    // sampling are intentionally separate so platform image decoding can be
    // added without changing mesh data.
    struct Texture {
        int width = 0;
        int height = 0;
        // Pixels are packed as 0xRRGGBBAA.
        std::vector<uint32_t> rgba8;
        uint64_t revision = 0;
    };

    struct Mesh {
        std::vector<Vec3> vertices;
        std::vector<std::array<int, 3>> triangles;
        // Optional flat colour per triangle. Empty means use colour for all.
        std::vector<Colour> triangle_colours;
        Colour colour;
        uint64_t revision = 0;
        // Optional UVs indexed like vertices. Empty means flat-colour mesh.
        std::vector<Vec2> uvs;
        Material material;
    };

    struct Transform {
        Vec3 position;
        // Euler rotation in radians, applied X then Y then Z.
        Vec3 rotation;
        Vec3 scale{1.0, 1.0, 1.0};
        double opacity = 1.0;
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
        bool set_mesh(InstanceId instance, const Mesh& mesh);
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

    TextureId create_texture(Texture texture);
    // Texture coordinates here are pixels from the top-left corner.
    void draw_texture_text(Texture& texture, int x, int y, const char* text, Colour colour, int scale = 1);
    TextureId load_texture(const char* path);
    bool destroy_texture(TextureId texture);
    bool sample_texture(TextureId texture, double u, double v,
                        TextureAddressMode address_u,
                        TextureAddressMode address_v,
                        uint32_t& rgb, double& alpha);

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
    void cursor_position(int& x, int& y);
    bool mouse_button_pressed(MouseButton button);
    bool mouse_button_held(MouseButton button);
    bool mouse_button_released(MouseButton button);
    void screen_size(int& width, int& height);
    void draw_ui_rect(int x, int y, int width, int height, Colour colour);
    void draw_ui_text(int x, int y, const char* text, Colour colour, int scale = 3);
    Vec3 camera_position();
    Vec3 camera_rotation();
    Vec3 camera_ray_direction(double screen_x, double screen_y);

    void move_camera(Vec3 local_direction, double distance);
    void rotate_camera(Vec3 rotation_radians);
    void reset_camera();

    double delta_time();

    void begin_frame();
    void render(const RenderList& render_list);
    void set_debug_ui_enabled(bool enabled);
    uint64_t framebuffer_hash();
    uint64_t framebuffer_count_not_colour(uint32_t packed_rgb);
    bool framebuffer_save_bmp(const char* path);
    void present();

    void shutdown();

}
