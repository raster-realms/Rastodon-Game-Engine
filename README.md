<p align="center">
  <img src="art/rastodon_logo.svg" alt="Rastodon Game Engine" width="560">
</p>

# Rastodon Game Engine

A small C++11 game engine for 3D games, and the core of the [Rastodon GDK](https://github.com/raster-realms/Rastodon-Game-Development-Kit), by [Raster Realms](https://raster-realms.com/).

To make a game, start with the GDK: it is the engine's friendly face, with a manual. This repository is the engine under it, and the GDK takes it as a submodule.

## What is here

- **`engine/`**: the engine. Scenes and objects, object graphs, assets, animation, physics, collision, sound, input, the user interface, and the renderer that runs render pipelines described in JSON. It draws through a graphics interface (`engine/rend`), so the platform underneath can change.
- **`platforms/`**: what runs the engine on a platform.
  - `gles/`: OpenGL and OpenGL ES (desktop and web), the render passes, and the shaders and pipelines the engine packs into itself (`gles/data`).
  - `diligent/`: Vulkan, Direct3D and Metal through Diligent Engine. Started, not finished.
  - `common/slang/`: the tool that makes the GLSL shaders from their Slang sources.

## Building

The engine is built as part of the GDK, with CMake and a C++11 compiler. On Windows, SDL2, GLEW and freeglut come with it.

For now the engine and the GLES platform build together: the engine still uses some of the GL code directly.

## Licence

MIT, see `LICENSE`. The code of others that it includes is listed in `THIRD_PARTY.md`.
