<p align="center">
  <img src="art/rastodon_logo.svg" alt="Rastodon Game Engine" width="560">
</p>

# Rastodon Game Engine

A small C++11 game engine for 3D games, and the core of the [Rastodon GDK](https://github.com/raster-realms/Rastodon-Game-Development-Kit), by [Raster Realms](https://raster-realms.com/).

To make a game, start with the GDK: it is the engine's friendly face, with a manual. This repository is the engine under it, and the GDK takes it as a submodule.

## Platforms

| Platform             | Draws with  | Built with                           |
| -------------------- | ----------- | ------------------------------------ |
| 🪟 Windows            | OpenGL      | Visual Studio 2019 or newer          |
| 🐧 Linux              | OpenGL      | GCC or Clang                         |
| 🌐 The browser        | WebGL 2     | [Emscripten](https://emscripten.org) |
| 🤖 Android 8 or newer | OpenGL ES 3 | the Android NDK                      |

How to build for the browser and Android: [platforms](platforms/README.md).

## What is here

- **`engine/`**: the engine. Scenes and objects, object graphs, assets, animation, physics, collision, sound, input, the user interface, and the renderer that runs render pipelines described in JSON. It draws through a graphics interface (`engine/rend`), so the platform underneath can change.
- **`platforms/`**: what runs the engine on a platform.
  - `gles/`: OpenGL on Windows and Linux, the render passes, and the shaders and pipelines the engine packs into itself (`gles/data`). `gles/es3` is the OpenGL ES 3 rendering, for the browser and Android.
  - `webgl2/`: the browser's window, input and sound.
  - `android/`: an Android phone's window, input, sound and files.
  - `common/slang/`: the tool that makes the GLSL shaders from their Slang sources.

## Support

Feedback and support are appreciated. Tell us what you make with it, what is missing and what gets in your way, in the [issues](https://github.com/raster-realms/Rastodon-Game-Engine/issues). And if you like the work, you can support it:

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/O5V42B9WB4)

If you wish to contribute as a developer, write to [team@raster-realms.com](mailto:team@raster-realms.com).

## List of Features

- 🎬 **Scenes and objects**: a scene of nodes with transforms, objects described in JSON, and object graphs that link them for gameplay.
- 📦 **Assets**: models in `.m3d`, textures, fonts, materials and asset lists in JSON, loaded from files or from zip packs; the engine's own files are packed into it.
- 🖼️ **Rendering**: render pipelines described in JSON, made of passes. It comes with a deferred pipeline (G-buffer, lights, shadows, ambient occlusion and probe lighting, bloom, antialiasing) and a simple forward one, and a game can add passes of its own.
- 💡 **Lights**: point, directional and sun lights, with shadows and light culling.
- ✨ **Effects**: particles, trails, billboards and decals.
- 🏃 **Animation**: skeletal animation with clips to play, loop and blend.
- 🧲 **Physics**: rigid bodies, shapes, contacts, constraints and joints.
- 💥 **Geometry and collision**: spheres, boxes, capsules, cylinders, convex shapes and triangle trees; ray casts, frustums, splines and navigation meshes.
- 🚪 **Visibility**: rooms and portals, so only what can be seen is drawn.
- 🔊 **Sound**: a mixer for sounds and music from Ogg Vorbis and MP3, with volume, pitch and fades.
- 🎮 **Input**: keyboard, mouse, game pads and touch.
- 🔘 **User interface**: controls drawn with the engine's fonts.
- 📐 **Debug drawing**: lines, shapes and icons drawn over the scene.

## Building

The engine is usually built as part of the GDK, which takes this repository in as a submodule. It builds on its own too, with CMake 3.16 or newer and a C++11 compiler:

```
cmake -S . -B build
cmake --build build --config Release
```

A game or the GDK takes it in with `add_subdirectory(<this folder> rastodon)` and links `rastodon`, or `rastodon_debug` for the engine with its checks. On Windows, SDL2 and GLEW come with it, and `rastodon_copy_runtime_dlls(<target>)` puts their DLLs beside a program. On Linux, install SDL2, GLEW and PulseAudio.

- **Shaders**: the GLSL is made from the `.slang` sources and lies beside them, so only who changes a shader needs the [Slang](https://github.com/shader-slang/slang) compiler: unpack it to `<build>/_deps/slang`, or name `slangc` with `-DSLANGC=<path>`.

For now the engine and the GLES platform build together: the engine still uses some of the GL code directly.

## Licence

MIT, see `LICENSE`. The code of others that it includes is listed in `THIRD_PARTY.md`.
