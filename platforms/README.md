# The browser and Android

Games on the Rastodon engine in the browser (WebGL 2, built with [Emscripten](https://emscripten.org)) and on Android phones (OpenGL ES 3, built with the NDK). Both draw with the same code.

- `gles/es3`: the rendering, for the classes that `gles/common` declares in its headers. The sources began as copies of the desktop's in `gles/common`: a fix in one is usually needed in the other.
- `webgl2`: the browser's window (a canvas, with keyboard, mouse, touch and gamepads) and sound.
- `android`: the same for a phone: a NativeActivity with touch, gamepads and keys, AAudio for the sound, and the files read where they lie in the package. No Java, no SDL.
- `common/posix`: the file and text calls, the same in both.

The engine takes the platform in by itself when it is configured with Emscripten or the NDK, and gives `rastodon_es3` (or `rastodon_es3_debug`) to link in place of `rastodon`. With the GDK a game links `gdk`, as on a desktop.

The shaders are used as they were made last: change them in a desktop build.

## In the browser

The game's `CMakeLists.txt` stays as it is, but for the page's name and the data:

```cmake
if (EMSCRIPTEN)
  set_target_properties(my_game PROPERTIES SUFFIX ".html")
  # a data folder, packed with the page:
  # target_link_options(my_game PRIVATE "SHELL:--preload-file ${CMAKE_SOURCE_DIR}/data@data")
endif()
```

```
emcmake cmake -S . -B build_web -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build_web
python -m http.server
```

A page needs a web server; it doesn't open as a file. Then: `http://localhost:8000/build_web/my_game.html`.

## On Android

The game is a shared library, and its `main` is renamed `rastodon_android_main`:

```cmake
if (ANDROID)
  add_library(my_game SHARED main.cpp)
  set_source_files_properties(main.cpp PROPERTIES COMPILE_DEFINITIONS main=rastodon_android_main)
else()
  add_executable(my_game main.cpp)
endif()
target_link_libraries(my_game gdk)
```

```
cmake -S . -B build_android -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=<ndk>/build/cmake/android.toolchain.cmake -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-26 -DANDROID_STL=c++_static
cmake --build build_android
```

The package (made with the Android SDK's tools) has the activity `android.app.NativeActivity` with `android.app.lib_name` set to the library, the data under `assets/`, not compressed, and `assets/files.txt` with a line `size path` for each file. The game opens them with plain `fopen("data/...")`; what it writes goes to its own folder on the phone.

The picture is 720 lines high at most, and is shown over the whole screen (`PICTURE_HEIGHT` in `android/androiddisplay.cpp`).
