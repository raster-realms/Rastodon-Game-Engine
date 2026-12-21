#ifndef ENGINE_GAME_RENDER_PIPELINE_H_
#define ENGINE_GAME_RENDER_PIPELINE_H_

#include "../structs.h"

// How a frame is made, read from a JSON file (data/pipelines): the textures the
// passes draw in, and the passes in their order.
//
//   {
//     "textures": [ { "name": "render_normal", "format": "rgba16f" }, ... ],
//     "passes": [
//       "gbuffer",
//       { "name": "bloom", "shader": "./shaders/common/screen/blur.frag" },
//       ...
//     ]
//   }
//
// Of a texture:
//   format  rgba8, rgba16f, rgba32f or depth
//   filter  nearest (when left out) or linear
//   size    render (the picture's, when left out) or shadow_map
//   debug   true: only in debug builds
// In the asset stores it is called "__" and its name.
//
// A pass is its name, or its name and:
//   shader    what it draws with: a .frag file in the data folder, or the name
//             of a shader of the assets
//   shaders   the same for a pass that has more of them, by what each is for
//   settings  values the shader gets, each a uniform with that name: a number,
//             up to four of them in a list, or true and false (an int)
// The engine has the passes of deferred_render_ctx::s_passes. Any other is the
// game's: it draws its shader over the whole picture, and calls the code the
// game has for it (deferred_render_ctx::add_pass). Such a pass can also have:
//   reads     the textures its shader gets: { uniform: texture }, "picture" is
//             the picture so far
//   writes    the texture it draws in; when left out the picture
struct render_pipeline
{
  enum texture_format
  {
    RGBA8,
    RGBA16F,
    RGBA32F,
    DEPTH,
  };

  struct texture
  {
    structs::string name;
    texture_format format;
    bool linear;
    bool shadow_size;
  };

  struct setting
  {
    structs::string name;
    float values[4];
    int count; // 0: true or false, in the first value
  };

  struct pass
  {
    structs::string name;
    structs::hashmap<structs::string, structs::string> shaders; // "shader" is the one with no name
    structs::list<setting> settings;
    structs::hashmap<structs::string, structs::string> reads;
    structs::string writes;

    const setting* find_setting(const char* key) const;
    float number(const char* key, float otherwise) const;
  };

  structs::list<texture> textures;
  structs::list<pass> passes;

  // False: what is wrong with the file is in `error`.
  bool load(const structs::string& path, structs::string& error);

  const texture* find_texture(const char* name) const;
  const pass* find_pass(const char* name) const;
  inline bool has_texture(const char* name) const { return find_texture(name) != NULL; }
  inline bool has_pass(const char* name) const { return find_pass(name) != NULL; }
};

#endif
