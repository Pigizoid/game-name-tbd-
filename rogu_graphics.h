#pragma once

namespace Graphics {

    struct Input;

    bool init();
    void poll_events();

    bool should_close();

    const Input& get_input();

    double delta_time();

    void begin_frame();
    void present();

    void shutdown();

}
