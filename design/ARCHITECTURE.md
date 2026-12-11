# Rogu architecture

The game is being built as a 2D game with a side-scrolling POV and with selective 3D elements.
The game rules do not depend on the renderer. A game state is converted into a
`RenderSnapshot`, which the graphics layer can draw using sprites, layered
meshes, particles, and effects.

```text
input -> GameState -> RenderSnapshot -> Graphics
             |
             +-> combat events -> FIFO activation queue
```

The application loop is now owned by `game.cpp`. It sends normalized
`SceneInput` values to the active scene and receives semantic `SceneOutput`
values such as `PlayRequested` or a requested scene transition.

```text
game.cpp
  └── SceneManager
       └── active Scene
            ├── Graphics::RenderList
            ├── scene-owned meshes and textures
            ├── UI state
            └── SceneOutput
```

## Initial boundaries

- `src/game`: run progression, combat, turns, events, and activation rules.
- `src/game/types.h`: small runtime data types shared by game systems.
- `src/content`: definitions and, later, scene/content loading.
- `src/presentation`: renderer-neutral visual descriptions.
- `src/presentation/scene.*`: scene lifecycle, normalized input, outputs, and
  scene preservation/recreation.
- `src/scenes`: concrete game screens and their UI composition.
- `rogu_graphics.*`: platform and rasterization implementation.
- `tests/rogu_tests.cpp`: benchmark and renderer diagnostics, kept separate
  from the game.

## Side-view presentation

The camera and gameplay should primarily use 2D coordinates (not strict). 3D meshes can be introduced in the presentation layer for particles, depth effects, props, and special interactions. `RenderLayer` provides intentional ordering without forcing the game simulation to know about camera or mesh details.

## Scene terminology

Use `SceneDefinition` for authored content, `SceneInstance` for the active game
location, and `RenderSnapshot` for what is visible. These should remain separate
even if the first scenes are created directly in C++.

Runtime scenes own presentation resources and temporary UI state, but never own
game truth such as HP, inventory, tile energy, or run progression. They can
request semantic actions; the game systems decide what those actions do.

## Scene UI structure

Define the screen in its scene `.cpp` file. Declare fixed content and controls
in the constructor or a named layout method nearby. Keep dynamic content close
to the scene state that drives it. For example, the Craft scene can declare a
header, a resource list, a details panel, and a footer. The list rows come from
the available resources, and the selected resource determines the panel content.

Layout determines where each element goes. A small screen can use fixed
rectangles. A larger screen can calculate rows, columns, or panels from the
available viewport and place elements within them. Use one set of resolved
bounds for rendering and input. Recalculate those bounds when the viewport or a
layout-affecting value changes. UI coordinates currently use a bottom-left
origin.

`render()` draws the scene content and UI in visual order. `update()` handles
input using the same layout. Shared controls can handle interactions such as
clicking a button, selecting a row, or dragging a slider. The scene interprets
the result, updates its temporary UI state, and calls the relevant game
system. It returns a `SceneOutput` when it needs a scene transition.

The fixed-size buttons in `SharedSceneHelpers` are the current example.
`add_button()` specifies the label, bounds, and click behavior in the scene
constructor. The helper uses those bounds for drawing and hit testing. New
layout code can live alongside the scene and move into shared UI code as more
screens need it. A scrollable panel needs a shared visible region for drawing
and hit testing, plus wheel input if the panel supports mouse-wheel scrolling.
