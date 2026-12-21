#ifndef ENGINE_SCENE_VISUAL_EFFECTS_EFFECTS_UTIL_H_
#define ENGINE_SCENE_VISUAL_EFFECTS_EFFECTS_UTIL_H_

#include "../../../math.h"
#include "../../../structs/string.h"

namespace data {
class game_object;
}

namespace gl {
class texture;
}

namespace scene {
class scene;

namespace visual {
namespace effects {

::scene::scene* scene_for_object(data::game_object* obj);

void pack_trail_transform(math::mat4& mat,
                          const math::vec3& pos,
                          const math::vec3& dir);

gl::texture* load_effects_texture(const structs::string& path);

math::vec2 quad_half_size(float size,
                          gl::texture* tex,
                          bool use_texture_aspect);

} // namespace effects
} // namespace visual
} // namespace scene

#endif
