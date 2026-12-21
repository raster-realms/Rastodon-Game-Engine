#include "./meshinstance.h"
#include <engine/rend/gl_constants.h>

#include "../../../data/memstore/memstore.h"
#include "../../../geom/transform.h"
#include "../../armature/armature_ctl_instance.h"
#include <platforms/gles/common/shaders/shader.h>

namespace scene {
namespace visual {

namespace {
static const unsigned int SKIN_ANIM_TEXTURE_UNIT = 7;

static int
skeleton_anim_frame_count(::scene::armature_ctl* ctl)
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
  return math::fmax(1, max_frames);
}

static structs::string
find_first_skin_anim_id(::scene::armature_ctl* ctl)
{
  if (ctl == NULL) {
    return structs::string();
  }
  for (uint32 ji = 0; ji < ctl->joints.size(); ++ji) {
    ::scene::animation* anim = ctl->joints[ji].animation;
    if (anim != NULL && !anim->id.is_empty()) {
      return anim->id;
    }
  }
  return structs::string();
}

static structs::string
skin_texture_bake_key(::scene::armature_ctl* ctl)
{
  if (ctl != NULL && !ctl->id.is_empty()) {
    return ctl->id;
  }
  if (ctl != NULL && !ctl->name.is_empty()) {
    return ctl->name;
  }
  return find_first_skin_anim_id(ctl);
}

static void
set_use_joint_anim_tex(gl::shader_program* prog, const int val)
{
  if (prog == NULL) {
    return;
  }
  gl::shader::uniform1i(prog->get_uniform_locat("useJointAnimTex"), val);
}
} // namespace

::scene::visual::mesh*
mesh_instance::get_mesh() const
{
  ::scene::visual::mesh* m = mesh_res.as_mesh();
  if (m != NULL) {
    return m;
  }
  return mDYN_CAST(::scene::visual::mesh*,
                   const_cast<mesh_instance*>(this)->drawable());
}

mesh_instance::mesh_instance()
  : ::scene::visual::drawable_instance()
  , mesh_res()
  , m_skin_anim_t(0.0f)
  , m_skin_anim_endfi(1u)
{
}

mesh_instance::mesh_instance(const data::mesh_ref& meshRes)
  : ::scene::visual::drawable_instance(*meshRes.as_mesh())
  , mesh_res(meshRes)
  , m_skin_anim_t(0.0f)
  , m_skin_anim_endfi(1u)
{
  ASSERT(get_mesh() != NULL);
}

mesh_instance::mesh_instance(::scene::visual::mesh& mesh)
  : ::scene::visual::drawable_instance(mesh)
  , mesh_res()
  , m_skin_anim_t(0.0f)
  , m_skin_anim_endfi(1u)
{
  const data::memstore_resource& mres =
    static_cast<const data::memstore_resource&>(mesh);
  if (mesh.storeref != NULL && mesh.binref != NULL && mres.id != cNPOS) {
    const _size binIdx = mesh.storeref->bin_index(mesh.binref);
    if (binIdx != cNPOS) {
      mesh_res = data::mesh_ref(mesh.storeref, mres.id, binIdx);
    }
  }
  ASSERT(get_mesh() != NULL);
}

mesh_instance::mesh_instance(::scene::visual::drawlist* drawlst)
  : ::scene::visual::drawable_instance(*drawlst)
  , mesh_res()
  , m_skin_anim_t(0.0f)
  , m_skin_anim_endfi(1u)
{
  ::scene::visual::mesh* msh =
    mDYN_CAST(::scene::visual::mesh*, drawlst->drawable_type());
  ASSERT(msh != NULL);
  mesh_res = msh->get_reference();
}

mesh_instance::mesh_instance(const mesh_instance& orig)
  : drawable_instance(orig)
  , mesh_res(orig.mesh_res)
  , armature_ctl_instance(orig.armature_ctl_instance.ref() != NULL
                            ? orig.armature_ctl_instance->clone()
                            : NULL)
  , m_skin_anim_t(orig.m_skin_anim_t)
  , m_skin_anim_endfi(orig.m_skin_anim_endfi)
{
}

mesh_instance::~mesh_instance() {}

bool
mesh_instance::shader_supports_gpu_skin(gl::shader_program* prog) const
{
  if (prog == NULL) {
    return false;
  }
  const uint32 texLoc = prog->get_uniform_locat("jointAnimTex");
  return texLoc != rend::consts::INVALID_INDEX && texLoc != (uint32)cNPOS32;
}

void
mesh_instance::try_bake_gpu_skin_texture(gl::shader_program* prog)
{
  if (!shader_supports_gpu_skin(prog) ||
      armature_ctl_instance.ref() == NULL) {
    return;
  }

  ::scene::armature_ctl_instance* ctl = armature_ctl_instance.ref();
  if (ctl->has_skin_texture()) {
    return;
  }

  structs::string clipId = skin_texture_bake_key(ctl->armature_ctl);
  if (!clipId.is_empty()) {
    ctl->ensure_skin_texture(clipId, 0);
  }
}

void
mesh_instance::upload_gpu_skin_uniforms(gl::shader_program* prog)
{
  if (prog == NULL || armature_ctl_instance.ref() == NULL) {
    return;
  }

  ::scene::armature_ctl_instance* ctl = armature_ctl_instance.ref();
  if (!ctl->has_skin_texture()) {
    return;
  }

  float frame0 = 0.0f;
  float blend = 0.0f;
  ctl->gpu_anim_frame_clamped(frame0, blend);

  drawable_instance::datactx* instData = dataobj();
  if (instData != NULL) {
    instData->m_params.x = frame0;
    instData->m_params.y = blend;
  }

  ctl->bind_skin_texture(prog, SKIN_ANIM_TEXTURE_UNIT);

  const _size paramsLoc =
    prog->cached_uniform_loc(gl::UL_DRAW_PARAMS, "params");
  if (paramsLoc != cNPOS && paramsLoc != (_size)rend::consts::INVALID_INDEX) {
    gl::shader::uniform4f(paramsLoc,
                          math::vec4(frame0, blend, 0.0f, 0.0f));
  }
}

void
mesh_instance::upload_cpu_skin_uniforms(::scene::visual::material* mat,
                                        gl::shader_program* prog)
{
  if (mat == NULL || prog == NULL || armature_ctl_instance.ref() == NULL) {
    return;
  }

  gl::shader* shader = mat->get_shader();
  if (shader == NULL) {
    return;
  }

  set_use_joint_anim_tex(prog, 0);

  const _size jointCount = armature_ctl_instance->joints_transforms.size();
  if (jointCount == 0) {
    return;
  }

  uint32 jntLoc = prog->cached_uniform_loc(
    gl::UL_JOINT_TRANSFORMS, "jointTransforms[0]");
  if (jntLoc == rend::consts::INVALID_INDEX || jntLoc == cNPOS32) {
    jntLoc = prog->cached_uniform_loc(
      gl::UL_JOINT_TRANSFORMS_ALT, "jointTransforms");
  }
  if (jntLoc == rend::consts::INVALID_INDEX || jntLoc == cNPOS32) {
    return;
  }

  const unsigned int uploadCount =
    jointCount > 64u ? 64u : (unsigned int)jointCount;
  shader->uniform16fxN(jntLoc,
                       armature_ctl_instance->joints_transforms.data(),
                       uploadCount,
                       false);
}

void
mesh_instance::on_instance_draw(::scene::visual::material* mat)
{
  ASSERT(ctx != NULL);
  ::scene::visual::mesh* mesh = get_mesh();
  if (ctx == NULL || armature_ctl_instance.ref() == NULL) {
    ::scene::visual::drawable_instance::on_instance_draw(mat);
    return;
  }

  if (drawlist->ref != NULL && drawlist->ref->skin_palette_instanced()) {
    ::scene::visual::drawable_instance::on_instance_draw(mat);
    return;
  }

  ASSERT(armature_ctl_instance->armature_ctl == mesh->get_armature_ctl());

  gl::shader* shader = mat->get_shader();
  gl::shader_program* prog = shader != NULL ? shader->active_program() : NULL;
  if (prog == NULL) {
    ::scene::visual::drawable_instance::on_instance_draw(mat);
    return;
  }

  ::scene::armature_ctl_instance* ctl = armature_ctl_instance.ref();
  ctl->update(0.0f);

  const bool wantGpuSkin = shader_supports_gpu_skin(prog) && ctl->skin_texture_used();
  if (wantGpuSkin) {
    try_bake_gpu_skin_texture(prog);
    if (ctl->has_skin_texture()) {
      prog->use();
      upload_gpu_skin_uniforms(prog);
      ::scene::visual::drawable_instance::on_instance_draw(mat);
      return;
    }
  }

  prog->use();
  upload_cpu_skin_uniforms(mat, prog);
  ::scene::visual::drawable_instance::on_instance_draw(mat);
}

void
mesh_instance::advance_skin_anim_preview(const float dt)
{
  if (armature_ctl_instance.ref() == NULL ||
      armature_ctl_instance->armature_ctl == NULL) {
    return;
  }

  ::scene::armature_ctl_instance* ctl = armature_ctl_instance.ref();
  if (ctl->armature_ctl == NULL) {
    return;
  }

  const int frameCount = skeleton_anim_frame_count(ctl->armature_ctl);
  if (frameCount <= 1) {
    return;
  }

  const float animDt = 1.0f / 25.0f;
  const float coeff = dt / animDt;
  if (m_skin_anim_t > 1.0f) {
    m_skin_anim_t -= 1.0f;
    m_skin_anim_endfi += 1u;
    if (m_skin_anim_endfi >= (uint32)frameCount) {
      m_skin_anim_endfi = 1u;
    }
  } else {
    m_skin_anim_t += coeff;
  }

  ctl->set_anim_frame(m_skin_anim_endfi - 1u, m_skin_anim_endfi, m_skin_anim_t);
}

void
mesh_instance::update(const float dt)
{
  drawable_instance::update(dt);

  if (armature_ctl_instance.ref() == NULL) {
    return;
  }

  armature_ctl_instance->update(dt);

  ::scene::visual::drawable_instance::datactx* instData = dataobj();
  if (instData != NULL && drawlist->ref != NULL &&
      drawlist->drawlist_index != cNPOS) {
    instData->m_params.z = (float)drawlist->drawlist_index;
    drawlist->ref->update_instances_data(this);
  }
}

void
mesh_instance::paused_update()
{
  drawable_instance::paused_update();

  if (armature_ctl_instance.ref() == NULL) {
    return;
  }

  armature_ctl_instance->update(0.0f);
}
} // namespace visual
} // namespace scene
