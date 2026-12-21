#include "./armature_skin_texture.h"
#include <engine/rend/gl_constants.h>

#include "./armature_ctl_instance.h"
#include "./armature_skin_palette.h"

#include <platforms/gles/common/shaders/shader.h>
#include <platforms/gles/common/shaders/shaderprogram.h>

#include <vector>

namespace scene {

namespace {

static uint16_t
float_to_half(const float value)
{
  union {
    float f;
    uint32_t u;
  } in;
  in.f = value;
  const uint32_t f = in.u;
  const uint16_t sign = (uint16_t)((f >> 16) & 0x8000);
  const uint32_t exp = (f >> 23) & 0xffu;
  const uint32_t mant = f & 0x7fffffu;
  if (exp == 255u) {
    return (uint16_t)(sign | 0x7c00u | (mant ? 0x0200u : 0u));
  }
  if (exp == 0u) {
    return sign;
  }
  const int newexp = (int)exp - 127 + 15;
  if (newexp >= 31) {
    return (uint16_t)(sign | 0x7c00u);
  }
  if (newexp <= 0) {
    if (newexp < -10) {
      return sign;
    }
    uint32_t m = mant | 0x800000u;
    m >>= (uint32_t)(1 - newexp);
    return (uint16_t)(sign | (m >> 13));
  }
  return (uint16_t)(sign | ((uint16_t)newexp << 10) | (mant >> 13));
}

static float
pack_half2_float(const uint16_t lo, const uint16_t hi)
{
  union {
    uint32_t u;
    float f;
  } bits;
  bits.u = (uint32_t)lo | ((uint32_t)hi << 16);
  return bits.f;
}

static float
vec4_component(const math::vec4& v, const int ri)
{
  if (ri == 0) {
    return v.x;
  }
  if (ri == 1) {
    return v.y;
  }
  if (ri == 2) {
    return v.z;
  }
  return v.w;
}

static int
skeleton_keyframe_count(armature_ctl* ctl)
{
  if (ctl == NULL) {
    return 1;
  }
  int max_frames = 1;
  for (uint32 ji = 0; ji < ctl->joints.size(); ++ji) {
    ::scene::animation* anim = ctl->joints[ji].animation;
    if (anim != NULL) {
      max_frames = math::fmax(max_frames, (int)anim->num_keyframes());
    }
  }
  return math::fmax(1, math::fmin(max_frames, SKIN_TEX_MAX_FRAMES));
}

static void
sample_skeleton_locals_keyframe(armature_ctl_instance& inst, int frame_index)
{
  armature_ctl* ctl = inst.armature_ctl;
  if (ctl == NULL) {
    return;
  }
  for (uint32 ji = 0; ji < ctl->joints.size(); ++ji) {
    ::scene::armature_ctl::armature_joint& joint = ctl->joints[ji];
    ::scene::animation* anim = joint.animation;
    if (anim != NULL && anim->num_keyframes() > 0) {
      const int keyfi =
        math::fmin(frame_index, (int)anim->num_keyframes() - 1);
      inst.local_joint_transforms[ji] = anim->frames[keyfi].transform;
    } else {
      inst.local_joint_transforms[ji] = joint.local_transform;
    }
  }
}

static structs::string
skin_texture_cache_id(armature_ctl* ctl, const structs::string& fallback_id)
{
  if (ctl != NULL && !ctl->id.is_empty()) {
    return ctl->id;
  }
  if (ctl != NULL && !ctl->name.is_empty()) {
    return ctl->name;
  }
  return fallback_id;
}

static void
write_joint_matrix(float* pixels,
                   int tex_width,
                   int bone_index,
                   int frame_index,
                   const math::mat4& mat)
{
  const math::vec4 cols[4] = { mat.right(), mat.up(), mat.dir(), mat.offset() };
  for (int ri = 0; ri < SKIN_TEX_FRAME_TEXEL_STRIDE; ++ri) {
    const int px = frame_index * SKIN_TEX_FRAME_TEXEL_STRIDE + ri;
    const int py = bone_index * SKIN_TEX_BONE_ROW_STRIDE + ri;
    const int base = (py * tex_width + px) * 4;
    pixels[base + 0] = vec4_component(cols[0], ri);
    pixels[base + 1] = vec4_component(cols[1], ri);
    pixels[base + 2] = vec4_component(cols[2], ri);
    pixels[base + 3] = vec4_component(cols[3], ri);
  }
}

static void
decompose_uniform_pos_quat_scale(const math::mat4& mat,
                                 math::vec3& pos,
                                 math::quat& rot,
                                 float& scale)
{
  pos = mat.getPos();
  math::vec3 x = mat.right().xyz();
  math::vec3 y = mat.up().xyz();
  math::vec3 z = mat.dir().xyz();
  const float lx = x.length();
  const float ly = y.length();
  const float lz = z.length();
  scale = (lx + ly + lz) / 3.0f;
  if (scale > 1e-6f) {
    x *= 1.0f / scale;
    y *= 1.0f / scale;
    z *= 1.0f / scale;
  }
  math::mat4 rotMat;
  rotMat.right().xyz() = x;
  rotMat.up().xyz() = y;
  rotMat.dir().xyz() = z;
  rot = rotMat.getRot().normal();
}

static void
write_palette_joint_matrix_internal(float* pixels,
                                    int tex_width,
                                    int palette_slot,
                                    int bone_index,
                                    const math::mat4& mat)
{
  math::vec3 pos;
  math::quat rot;
  float scale = 1.0f;
  decompose_uniform_pos_quat_scale(mat, pos, rot, scale);

  const int px = bone_index;
  const int py = palette_slot;
  const int base = (py * tex_width + px) * 4;
  const uint16_t hpx = float_to_half(pos.x);
  const uint16_t hpy = float_to_half(pos.y);
  const uint16_t hpz = float_to_half(pos.z);
  const uint16_t hs = float_to_half(scale);
  const uint16_t hqx = float_to_half(rot.x);
  const uint16_t hqy = float_to_half(rot.y);
  const uint16_t hqz = float_to_half(rot.z);
  const uint16_t hqw = float_to_half(rot.w);
  pixels[base + 0] = pack_half2_float(hpx, hpy);
  pixels[base + 1] = pack_half2_float(hpz, hs);
  pixels[base + 2] = pack_half2_float(hqx, hqy);
  pixels[base + 3] = pack_half2_float(hqz, hqw);
}

} // namespace

bool
bake_armature_skin_texture(armature_ctl_instance& inst,
                           const structs::string& anim_id,
                           int requested_frames,
                           gl::texture*& out_texture,
                           int& out_frame_count)
{
  armature_ctl* ctl = inst.armature_ctl;
  if (ctl == NULL) {
    return false;
  }

  const structs::string cache_id =
    skin_texture_cache_id(ctl, anim_id);
  if (cache_id.is_empty()) {
    return false;
  }

  const int joint_count =
    math::fmin((int)ctl->joints.size(), SKIN_TEX_MAX_JOINTS);
  if (joint_count <= 0) {
    return false;
  }

  inst.init_transform_arrays();

  int frame_count = skeleton_keyframe_count(ctl);
  if (requested_frames > 0) {
    frame_count = math::fmax(1, math::fmin(requested_frames, frame_count));
  }

  const int tex_width = frame_count * SKIN_TEX_FRAME_TEXEL_STRIDE;
  const int tex_height = joint_count * SKIN_TEX_BONE_ROW_STRIDE;
  std::vector<float> pixels((size_t)tex_width * (size_t)tex_height * 4u, 0.0f);

  for (int fi = 0; fi < frame_count; ++fi) {
    sample_skeleton_locals_keyframe(inst, fi);
    inst.update(0.0f);
    for (int ji = 0; ji < joint_count; ++ji) {
      write_joint_matrix(pixels.data(),
                         tex_width,
                         ji,
                         fi,
                         inst.joints_transforms[ji]);
    }
  }

  release_armature_skin_texture(out_texture);

  structs::string tex_name = "skin_anim_";
  tex_name += cache_id;
  out_texture = new gl::texture(tex_name.cstr(),
                                (uint32)tex_width,
                                (uint32)tex_height,
                                rend::consts::RGBA,
                                rend::consts::RGBA32F,
                                rend::consts::FLOAT,
                                gl::texture::tex_params(rend::consts::WRAP_CLAMP_TO_EDGE,
                                                       rend::consts::WRAP_CLAMP_TO_EDGE,
                                                       rend::consts::FILTER_NEAREST,
                                                       rend::consts::FILTER_NEAREST));
  if (out_texture != NULL) {
    out_texture->upload_sub_image(0,
                                  0,
                                  (uint32)tex_width,
                                  (uint32)tex_height,
                                  pixels.data());
  }
  out_frame_count = frame_count;
  return out_texture != NULL;
}

void
release_armature_skin_texture(gl::texture*& texture)
{
  if (texture != NULL) {
    delete texture;
    texture = NULL;
  }
}

void
write_palette_joint_matrix(float* pixels,
                           int tex_width,
                           int palette_slot,
                           int bone_index,
                           const math::mat4& mat)
{
  write_palette_joint_matrix_internal(
    pixels, tex_width, palette_slot, bone_index, mat);
}

bool
ensure_skin_palette_texture(gl::texture*& out_texture,
                            int& out_slot_capacity,
                            int& out_layout_version,
                            int requested_slots)
{
  const int slot_capacity = math::fmax(1, requested_slots);
  const int tex_width = SKIN_PALETTE_TEX_WIDTH;
  int32 iformat = 0;
  uint32 typ = 0;
  if (out_texture != NULL) {
    out_texture->getFormatInfo(iformat, typ);
  }
  if (out_texture != NULL && out_slot_capacity >= slot_capacity &&
      out_layout_version == SKIN_PALETTE_LAYOUT_VERSION &&
      out_texture->getWidth() == tex_width && iformat == rend::consts::RGBA32F &&
      typ == rend::consts::FLOAT) {
    return true;
  }

  release_skin_palette_texture(out_texture);

  const int tex_height = slot_capacity * SKIN_PALETTE_SLOT_HEIGHT;
  out_texture = new gl::texture("skin_palette",
                                (uint32)tex_width,
                                (uint32)tex_height,
                                rend::consts::RGBA,
                                rend::consts::RGBA32F,
                                rend::consts::FLOAT,
                                gl::texture::tex_params(rend::consts::WRAP_CLAMP_TO_EDGE,
                                                       rend::consts::WRAP_CLAMP_TO_EDGE,
                                                       rend::consts::FILTER_NEAREST,
                                                       rend::consts::FILTER_NEAREST));
  if (out_texture == NULL) {
    out_slot_capacity = 0;
    out_layout_version = 0;
    return false;
  }

  std::vector<float> zeros((size_t)tex_width * (size_t)tex_height * 4u, 0.0f);
  out_texture->upload_sub_image(0,
                                0,
                                (uint32)tex_width,
                                (uint32)tex_height,
                                zeros.data());
  out_slot_capacity = slot_capacity;
  out_layout_version = SKIN_PALETTE_LAYOUT_VERSION;
  return true;
}

void
upload_skin_palette_slot(float* pixels,
                         int tex_width,
                         int palette_slot,
                         int joint_count,
                         const math::mat4* joint_matrices)
{
  if (pixels == NULL || joint_matrices == NULL || joint_count <= 0) {
    return;
  }
  const int upload_joints =
    math::fmin(joint_count, SKIN_TEX_MAX_JOINTS);
  for (int ji = 0; ji < upload_joints; ++ji) {
    write_palette_joint_matrix_internal(pixels,
                                        tex_width,
                                        palette_slot,
                                        ji,
                                        joint_matrices[ji]);
  }
}

void
set_joint_anim_tex_enabled(gl::shader_program* prog, const int enabled)
{
  if (prog == NULL) {
    return;
  }
  gl::shader::uniform1i(prog->get_uniform_locat("useJointAnimTex"), enabled);
}

bool
upload_joint_transform_uniforms(gl::shader_program* prog,
                                gl::shader* shader,
                                const math::mat4* joint_matrices,
                                const int joint_count)
{
  if (prog == NULL || shader == NULL || joint_matrices == NULL ||
      joint_count <= 0) {
    return false;
  }

  uint32 jntLoc = prog->cached_uniform_loc(
    gl::UL_JOINT_TRANSFORMS, "jointTransforms[0]");
  if (jntLoc == rend::consts::INVALID_INDEX || jntLoc == (uint32)cNPOS32) {
    jntLoc = prog->cached_uniform_loc(gl::UL_JOINT_TRANSFORMS_ALT, "jointTransforms");
  }
  if (jntLoc == rend::consts::INVALID_INDEX || jntLoc == (uint32)cNPOS32) {
    return false;
  }

  const unsigned int uploadCount =
    joint_count > SKIN_TEX_MAX_JOINTS ? (unsigned int)SKIN_TEX_MAX_JOINTS
                                      : (unsigned int)joint_count;
  shader->uniform16fxN(jntLoc, joint_matrices, uploadCount, false);
  set_joint_anim_tex_enabled(prog, 0);
  return true;
}

void
bind_skin_palette_texture(gl::shader_program* prog,
                          gl::texture* texture,
                          unsigned int texture_unit)
{
  if (prog == NULL || texture == NULL) {
    return;
  }
  prog->use();
  texture->bind(texture_unit);
  gl::shader::uniform1i(prog->get_uniform_locat("jointAnimTex"), (int)texture_unit);
  gl::shader::uniform1i(prog->get_uniform_locat("useJointAnimTex"), 1);
}

void
release_skin_palette_texture(gl::texture*& texture)
{
  if (texture != NULL) {
    delete texture;
    texture = NULL;
  }
}

} // namespace scene
