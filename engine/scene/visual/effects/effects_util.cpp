#include "./effects_util.h"
#include <engine/rend/gl_constants.h>

#include "../../../data/memstore/memstore.h"
#include "../../../data/memstore/memstore_resource.h"
#include "../../../data/objects/object.h"
#include "../../../game/game.h"
#include "../../scene.h"

namespace scene {
namespace visual {
namespace effects {

::scene::scene*
scene_for_object(data::game_object* obj)
{
  if (obj == NULL) {
    return ::scene::scene::active_scene;
  }
  if (obj->scene_node().ref() != NULL &&
      obj->scene_node()->get_active_scene() != NULL) {
    return obj->scene_node()->get_active_scene();
  }
  return ::scene::scene::active_scene;
}

void
pack_trail_transform(math::mat4& mat,
                     const math::vec3& pos,
                     const math::vec3& dir_in)
{
  math::vec3 dir = dir_in;
  if (dir.length2() < 1e-8f) {
    dir = math::vec3(0.0f, 0.0f, 1.0f);
  } else {
    dir = dir.normal();
  }

  math::vec3 right = math::vec3(0.0f, 1.0f, 0.0f).cross(dir);
  if (right.length2() < 1e-8f) {
    right = math::vec3(1.0f, 0.0f, 0.0f);
  } else {
    right = right.normal();
  }
  math::vec3 up = dir.cross(right).normal();

  mat.offset() = math::vec4(pos, 0.0f);
  mat.up() = math::vec4(up, 0.0f);
  mat.dir() = math::vec4(dir, 0.0f);
  mat.right() = math::vec4(right, 0.0f);
}

gl::texture*
load_effects_texture(const structs::string& path)
{
  if (path.getLength() == 0 || game_instance == NULL ||
      game_instance->assets == NULL) {
    return NULL;
  }

  data::memstore* store = game_instance->assets;
  const _size existing = store->textures.find_index(path);
  if (existing != cNPOS) {
    data::texture_ref texRef(store, existing, cNPOS);
    gl::texture* tex = texRef.get_texture();
    if (tex != NULL) {
      return tex;
    }
  }

  // (not repeated: the picture's one edge would show at the other)
  const gl::texture::tex_params params(rend::consts::WRAP_CLAMP_TO_EDGE,
                                       rend::consts::WRAP_CLAMP_TO_EDGE,
                                       rend::consts::FILTER_LINEAR,
                                       rend::consts::FILTER_LINEAR);
  if (!store->load_texture(path, path, NULL, params)) {
    return NULL;
  }

  const _size loaded = store->textures.find_index(path);
  if (loaded == cNPOS) {
    return NULL;
  }
  data::texture_ref texRef(store, loaded, cNPOS);
  return texRef.get_texture();
}

math::vec2
quad_half_size(float size, gl::texture* tex, bool use_texture_aspect)
{
  const float half = math::fmax(size * 0.5f, 0.001f);
  math::vec2 out(half, half);
  if (!use_texture_aspect || tex == NULL) {
    return out;
  }

  const float tw = (float)tex->width();
  const float th = (float)tex->height();
  if (tw <= 0.0f || th <= 0.0f) {
    return out;
  }

  const float maxDim = math::fmax(tw, th);
  out.x = half * (tw / maxDim);
  out.y = half * (th / maxDim);
  return out;
}

} // namespace effects
} // namespace visual
} // namespace scene
