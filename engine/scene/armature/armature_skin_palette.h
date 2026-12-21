#ifndef ENGINE_SCENE_ARMATURE_SKIN_PALETTE_H_
#define ENGINE_SCENE_ARMATURE_SKIN_PALETTE_H_

#include "../../ext.h"
#include "platforms/gles/common/texture.h"
#include "../../math.h"
#include "./armature_skin_texture.h"

namespace gl {
class shader_program;
}

namespace scene {

static const int SKIN_PALETTE_TEXELS_PER_JOINT = 1;
static const int SKIN_PALETTE_TEX_WIDTH =
  SKIN_TEX_MAX_JOINTS * SKIN_PALETTE_TEXELS_PER_JOINT;
static const int SKIN_PALETTE_SLOT_HEIGHT = 1;
static const int SKIN_PALETTE_LAYOUT_VERSION = 5;

void write_palette_joint_matrix(float* pixels,
                                int tex_width,
                                int palette_slot,
                                int bone_index,
                                const math::mat4& mat);

bool ensure_skin_palette_texture(gl::texture*& out_texture,
                                 int& out_slot_capacity,
                                 int& out_layout_version,
                                 int requested_slots);

void upload_skin_palette_slot(float* pixels,
                              int tex_width,
                              int palette_slot,
                              int joint_count,
                              const math::mat4* joint_matrices);

void bind_skin_palette_texture(gl::shader_program* prog,
                               gl::texture* texture,
                               unsigned int texture_unit);

void set_joint_anim_tex_enabled(gl::shader_program* prog, int enabled);

bool upload_joint_transform_uniforms(gl::shader_program* prog,
                                     gl::shader* shader,
                                     const math::mat4* joint_matrices,
                                     int joint_count);

void release_skin_palette_texture(gl::texture*& texture);

} // namespace scene

#endif
