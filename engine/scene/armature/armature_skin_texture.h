#ifndef ENGINE_SCENE_ARMATURE_SKIN_TEXTURE_H_
#define ENGINE_SCENE_ARMATURE_SKIN_TEXTURE_H_

#include "../../ext.h"
#include "platforms/gles/common/texture.h"

namespace scene {

class armature_ctl;
class armature_ctl_instance;

static const int SKIN_TEX_BONE_ROW_STRIDE = 3;
static const int SKIN_TEX_FRAME_TEXEL_STRIDE = 3;
static const int SKIN_TEX_LAYOUT_VERSION = 3;
static const int SKIN_TEX_MAX_FRAMES = 1000;
static const int SKIN_TEX_MAX_JOINTS = 64;

bool bake_armature_skin_texture(armature_ctl_instance& inst,
                                const structs::string& anim_id,
                                int requested_frames,
                                gl::texture*& out_texture,
                                int& out_frame_count);

void release_armature_skin_texture(gl::texture*& texture);

} // namespace scene

#endif
