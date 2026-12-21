# Third-party code

The engine is MIT licensed (see `LICENSE`). It includes, or is partly made from, the work of others under their own licences. Each library's licence is in its folder or at the top or end of its files.

## Included

| What | Where | Licence |
|---|---|---|
| [SDL2](https://www.libsdl.org/) | `platforms/common/3rdparty/SDL2` | zlib |
| [GLEW](https://glew.sourceforge.net/) | `platforms/gles/3rdparty/glew` | Modified BSD, MIT (Mesa 3-D and Khronos parts) |
| [freeglut](https://freeglut.sourceforge.net/) | `platforms/gles/3rdparty/glut` | MIT (X-Consortium) |
| [stb](https://github.com/nothings/stb): `stb_image`, `stb_truetype`, `stb_vorbis` | `engine/3rdparty/stb` | Public domain or MIT |
| [dr_mp3](https://github.com/mackron/dr_libs) | `engine/3rdparty/dr_mp3` | Public domain or MIT-0 |
| [cute_headers](https://github.com/RandyGaul/cute_headers): `cute_filewatch`, `cute_huff`, `cute_time` | `engine/3rdparty/cute_headers` | zlib or public domain |
| [Model 3D](https://gitlab.com/bztsrc/model3d) (`m3d.h`) | `engine/3rdparty/m3d` | MIT |
| [jsmn](https://github.com/zserge/jsmn) | `engine/3rdparty/jsmn` | MIT |
| jsmnpp | `engine/data/json` (`jsmnpp.LICENSE`) | BSD 3-clause |
| [kuba zip](https://github.com/kuba--/zip) | `engine/3rdparty/kuba_zip` | Unlicense (public domain) |
| [dirent for Windows](https://github.com/tronkko/dirent) | `engine/3rdparty/dirent` | MIT |
| [ProggyClean](https://github.com/bluescan/proggyfonts) font | `engine/resources/default_font.ttf` | MIT |

## Adapted

Code that started from another project and was changed for the engine. Each such file says so at its top.

| What | Where | Licence |
|---|---|---|
| [cannon.js](https://github.com/schteppe/cannon.js) | `engine/physics` (`LICENSE.txt`) | MIT |
| [ReactPhysics3D](https://www.reactphysics3d.com/) memory allocators | `engine/memory` (`LICENSE.txt`) | zlib |

## Fetched when building

Not in this repository: CMake downloads it the first time its part is built.

| What | Used by | Licence |
|---|---|---|
| [DiligentCore](https://github.com/DiligentGraphics/DiligentCore) v2.5.6 | `platforms/diligent` (not finished) | Apache 2.0 |

## Used, not included

| What | Used by | Licence |
|---|---|---|
| [Slang](https://github.com/shader-slang/slang) (`slangc`) | `platforms/common/slang/shader_tool`, only to remake the shaders from their `.slang` sources | Apache 2.0 with LLVM exception |
