#include "./drawlist.h"
#include <engine/rend/gl_constants.h>

#include <engine/rend/rend.h>

#include "../../../game/game.h"
#include "../../../macros.h"
#include "../../../settings.h"
#include "../../armature/armature_skin_palette.h"
#include "../../lights/light_culling.h"
#include "../../scene.h"
#include "../effects/effects.h"
#include "../meshes/meshinstance.h"
#include "./material.h"

#include "../../../data/objects/object.h"
#include "../../../structs/sort.h"


namespace scene {
namespace visual {

namespace {
static const unsigned int SKIN_PALETTE_TEXTURE_UNIT = 7;

bool
uniform_loc_valid(const _size loc)
{
  return loc != cNPOS && loc != (_size)rend::consts::INVALID_INDEX;
}

bool
instance_needs_per_draw_setup(::scene::visual::drawable_instance* inst)
{
  if (inst == NULL || inst->drawable() == NULL) {
    return false;
  }
  if (inst->drawable()->get_drawable_type() !=
      ::scene::visual::drawable_type::DRAWTYPE_SKINNED_MESH) {
    return false;
  }
  return inst->drawable()->get_drawable_type() ==
         ::scene::visual::drawable_type::DRAWTYPE_SKINNED_MESH;
}

bool
skip_shadow_caster_draw(::scene::visual::drawable_instance* inst,
                        const gl::shader_program::program_type shadertype)
{
  if (shadertype != gl::shader_program::PROGRAM_SHADOWPASS || inst == NULL) {
    return false;
  }
  math::vec3 sunDir;
  if (inst->sun_bake_caster && ::scene::sun_billboard_bake(sunDir)) {
    return false;
  }
  return !::scene::should_draw_shadow_caster(inst->ctx);
}

} // namespace

#ifdef ENV_MODE_DEBUG
static float
editor_highlight_style_y(data::game_object* gobj, const float fallbackY)
{
  if (gobj == NULL) {
    return fallbackY;
  }
  if (gobj->drawable_inst().ref() != NULL &&
      gobj->drawable_inst()->dataobj() != NULL) {
    return gobj->drawable_inst()->dataobj()->m_editor_params.y;
  }
  return fallbackY;
}
#endif

::scene::visual::material* drawlist::last_bound_mat = NULL;
gl::shader_program* drawlist::last_bound_prog = NULL;
bool drawlist::last_bound_touched = false;

namespace {

unsigned int s_skin_palette_frame_gen = 0;
_size s_layout_ids = 0;

} // namespace

void
drawlist::begin_skin_palette_frame()
{
  ++s_skin_palette_frame_gen;
}

drawlist::drawlist(
  drawable* drawtype,
  ::scene::scene* scn,
  /*::scene::visual::material* mat,*/ _size maxNumInstancesPerBuffer,
  const material_refs_list* overrideMaterials)
  : m_drawable_type(drawtype)
  , m_scene(scn)
  , m_max_instance_per_buffer(maxNumInstancesPerBuffer)
  , m_is_hw_instanced(false)
  , m_is_skinned_drawable(false)
  , m_override_materials(
      overrideMaterials != NULL
        ? new material_refs_list(*overrideMaterials)
        : NULL) // Copied from the original, because the
                // drawlist owns the overrides materials list.
  , m_layout_id(++s_layout_ids)
  , m_invisible_ptr(0)
  , call_on_instance_draw(false)
  , m_skin_palette_instanced(false)
  , m_skin_palette_upload_gen(0)
  , m_skin_palette_uniform_path(false)
  , m_skin_palette_texture(NULL)
  , m_skin_palette_slot_capacity(0)
  , m_skin_palette_layout_version(0)
{
  ASSERT(m_drawable_type != NULL); // && m_material != NULL);

  const ::scene::visual::material_refs_list& matRefs = material_refs();

  // Reserve total instances space
  try_resize();

  if (m_drawable_type != NULL) {
    m_is_skinned_drawable =
      m_drawable_type->get_drawable_type() ==
      ::scene::visual::drawable_type::DRAWTYPE_SKINNED_MESH;
  }

  // Creates an initial drawable instances buffer, according to material ref
  // types.
  if (matRefs.size() > 0) {
    ::scene::visual::material* mat = matRefs[0].as_material();
    if (mat != NULL) {
      set_hw_instanced(mat->is_for_instanced_rendering(m_is_skinned_drawable));
      if (m_is_hw_instanced && m_drawable_type != NULL &&
          m_drawable_type->get_drawable_type() ==
            ::scene::visual::drawable_type::DRAWTYPE_SKINNED_MESH) {
        m_skin_palette_instanced = true;
        call_on_instance_draw = false;
      }
    }
  }
}

drawlist::~drawlist()
{
  mSAFE_DELETE(m_override_materials);

  ::scene::release_skin_palette_texture(m_skin_palette_texture);
  m_skin_palette_slot_capacity = 0;
  m_skin_palette_layout_version = 0;
  m_skin_palette_pixels.clear();

  clear();
  // delete vbos
  for (_size bi_ = 0; bi_ < m_instances_buffers.size(); bi_++) {
    drawable_instances_buffer& buff_ = m_instances_buffers[bi_];
    if (buff_.first != rend::INVALID_BUFFER) {
      rend::context()->delete_buffers(1, &buff_.first);
      buff_.first = rend::INVALID_BUFFER;
      buff_.second = false;
    }
  }
  m_instances_buffers.clear();
}

::scene::visual::material*
drawlist::get_drawlist_material(const _size& locatmatid)
{
  const material_refs_list& materialRefs = material_refs();
  ASSERT(materialRefs.size() > 0);
  const _size last = materialRefs.size() - 1;
  return materialRefs[locatmatid < last ? locatmatid : last].as_material();
}

void
drawlist::bind_material(gl::shader_program::program_type shadertype,
                        const _size locmatid,
                        gl::shader*& shaderRefOut)
{
  ASSERT(locmatid != cNPOS);

  ::scene::visual::material* mat = get_drawlist_material(
    locmatid); // settings->query_mat(m_drawable_type->material_ids()[locmatid].second);
  if (mat == NULL || mat->m_shader == NULL) {
    // (its material was deleted while something still shows it: not drawn)
    if (!m_told_no_material) {
      m_told_no_material = true;
      const ::scene::visual::mesh* shown = dynamic_cast<const ::scene::visual::mesh*>(m_drawable_type);
      mLOG(platf::log_type::ERROR, "drawlist: mesh \"%s\" has no material for its part %d, it is not drawn",
           shown != NULL ? shown->name.cstr() : "?", (int)locmatid);
    }
    shaderRefOut = NULL;
    return;
  }
  gl::shader* matshad = mat->m_shader;
  const bool useSkinned = m_is_skinned_drawable && matshad->has_skinned_program();
  matshad->set_active_program(shadertype, useSkinned);
  gl::shader_program* shadprog = matshad->active_program();
  const bool shadow_pass =
    shadertype == gl::shader_program::PROGRAM_SHADOWPASS;
  const bool bind_shadow_uniforms =
    shadow_pass && mat->shadow_bind_textures;
  if (drawlist::last_bound_mat == mat && drawlist::last_bound_prog == shadprog &&
      shadprog != NULL) {
    shadprog->use();
    // (still bound from the list before)
    if (last_bound_touched && (!shadow_pass || bind_shadow_uniforms)) {
      mat->vars.bind_uniforms();
    }
    last_bound_touched = false;
    shaderRefOut = matshad;
    return;
  }

  if (!shadow_pass && drawlist::last_bound_mat != NULL) {
    // unbind last shader stuff
    _size last_bound_tex_num =
      drawlist::last_bound_mat->vars.uniforms_texmap.size();

    // unbind last bound textures
    for (int lti = 0; lti < last_bound_tex_num; lti++) {
      gl::texture::unbind(lti);
    }
  }

  ASSERT(matshad != NULL);
  shaderRefOut = matshad;

  if (shadprog == NULL) {
    return;
  }

  shadprog->use();

  mat->bind();
  if (!shadow_pass || bind_shadow_uniforms) {
    mat->vars.bind_uniforms();
  }

  drawlist::last_bound_mat = mat;
  drawlist::last_bound_prog = shadprog;
  drawlist::last_bound_touched = false;

  /*_size mind_locat__= mCACHE(
      m_matshad_locat_store
    , locmatid*100+shadertype
    , shadprog->get_uniform_locat("mat_index")
  );
  gl::shader::uniform1i(mind_locat__, locmatid);*/
}

view_volume::view_volume(const math::mat4& view, const math::mat4& p)
  : view(view)
{
  // (left, right, bottom, top, near, of the projection's rows)
  const math::vec4 x(p.e00, p.e01, p.e02, p.e03), y(p.e10, p.e11, p.e12, p.e13), z(p.e20, p.e21, p.e22, p.e23),
    w(p.e30, p.e31, p.e32, p.e33);
  const math::vec4 rows[5] = { x, x, y, y, z };
  for (int i = 0; i < 5; ++i) {
    const float way = i == 1 || i == 3 ? -1.0f : 1.0f;
    planes[i] = math::vec4(w.x + rows[i].x * way, w.y + rows[i].y * way, w.z + rows[i].z * way, w.w + rows[i].w * way);
    lengths[i] = math::vec3(planes[i].x, planes[i].y, planes[i].z).length();
  }
}

bool
view_volume::sees(const math::vec3& c, float radius) const
{
  const math::vec3 at(view.e00 * c.x + view.e01 * c.y + view.e02 * c.z + view.e03,
                      view.e10 * c.x + view.e11 * c.y + view.e12 * c.z + view.e13,
                      view.e20 * c.x + view.e21 * c.y + view.e22 * c.z + view.e23);
  for (int i = 0; i < 5; ++i) {
    if (planes[i].x * at.x + planes[i].y * at.y + planes[i].z * at.z + planes[i].w < -radius * lengths[i]) {
      return false;
    }
  }
  return true;
}

float
view_volume::depth(const math::vec3& c) const
{
  // (its distance from the near plane)
  const math::vec3 at(view.e00 * c.x + view.e01 * c.y + view.e02 * c.z + view.e03,
                      view.e10 * c.x + view.e11 * c.y + view.e12 * c.z + view.e13,
                      view.e20 * c.x + view.e21 * c.y + view.e22 * c.z + view.e23);
  return (planes[4].x * at.x + planes[4].y * at.y + planes[4].z * at.z + planes[4].w) / math::fmax(lengths[4], 1e-6f);
}

bool
drawlist::culls_instances() const
{
  return !call_on_instance_draw && m_drawable_type->get_drawable_type() == ::scene::visual::drawable_type::DRAWTYPE_MESH;
}

void
drawlist::instance_ball(const _size i, const math::vec3& middle, const float size, math::vec3& center, float& radius)
{
  m_drawable_instances[i]->update_basis();
  const drawable_instance::datactx& at = m_instances_data_buffer[i];
  // (as the vertex shaders place it)
  const math::mat3& s = at.m_scale;
  const math::vec3 a(s.e00, s.e10, s.e20), b(s.e01, s.e11, s.e21), c(s.e02, s.e12, s.e22);
  const math::vec3 p(a.dot(middle), b.dot(middle), c.dot(middle));
  const math::vec3 q(at.m_rot.x, at.m_rot.y, at.m_rot.z);
  center = p + q.cross(q.cross(p) + p * at.m_rot.w) * 2.0f + at.m_pos;
  // (some room for shaders that move its vertices: plants in the wind)
  radius = size * 0.5f * math::fmax(a.length(), math::fmax(b.length(), c.length())) * 1.1f + 0.5f;
}

bool
drawlist::is_out_of_view(const view_volume& seen, float& nearest)
{
  static const _size FEW = 8; // (of a longer list, those in view are found as it is drawn)
  nearest = 0.0f;
  math::vec3 lo, hi;
  if (m_invisible_ptr > FEW || !culls_instances() ||
      !static_cast<::scene::visual::mesh*>(m_drawable_type)->local_box(lo, hi)) {
    return false;
  }
  const math::vec3 middle = (lo + hi) * 0.5f;
  bool out = true;
  for (_size i = 0; i < m_invisible_ptr; ++i) {
    if (m_drawable_instances[i] == NULL) {
      continue;
    }
    math::vec3 center;
    float radius = 0.0f;
    instance_ball(i, middle, (hi - lo).length(), center, radius);
    if (seen.sees(center, radius)) {
      const float away = seen.depth(center) - radius;
      nearest = out ? away : math::fmin(nearest, away);
      out = false;
    }
  }
  return out;
}

void
drawlist::draw(const gl::shader_program::program_type shadertype,
               const _size locmatid,
               const view_volume* seen)
{
  if (call_on_instance_draw || m_is_skinned_drawable) {
    last_bound_touched = true;
  }
  if (m_is_hw_instanced && !call_on_instance_draw) {
    m_skin_palette_uniform_path = false;
    if (m_skin_palette_instanced && last_bound_prog != NULL &&
        last_bound_mat != NULL && last_bound_mat->m_shader != NULL) {
      m_skin_palette_uniform_path = try_upload_skin_uniform_fast_path(
        last_bound_prog, last_bound_mat->m_shader);
      if (!m_skin_palette_uniform_path &&
          m_skin_palette_upload_gen != s_skin_palette_frame_gen) {
        for (_size upload_bufi = 0; upload_bufi < m_instances_buffers.size();
             ++upload_bufi) {
          if (upload_bufi * m_max_instance_per_buffer > m_invisible_ptr) {
            break;
          }
          const _size upload_num_instances =
            (m_invisible_ptr > m_max_instance_per_buffer * (upload_bufi + 1))
              ? m_max_instance_per_buffer
              : m_invisible_ptr - m_max_instance_per_buffer * upload_bufi;
          upload_skin_palette_for_buffer(upload_bufi, upload_num_instances);
        }
        m_skin_palette_upload_gen = s_skin_palette_frame_gen;
      }

      if (!m_skin_palette_uniform_path) {
        bind_skin_palette(last_bound_prog);
      }
    }

    bool instanced_layout_bound = false;
    for (_size bufi = 0; bufi < m_instances_buffers.size(); bufi++) {
      // check if we need to continue drawing buffers, or stop here
      if (bufi * m_max_instance_per_buffer > m_invisible_ptr) {
        break;
      }

      // num of instances to draw
      const _size num_instances =
        (m_invisible_ptr > m_max_instance_per_buffer * (bufi + 1))
          ? m_max_instance_per_buffer
          : m_invisible_ptr - m_max_instance_per_buffer * bufi;

      if (shadertype == gl::shader_program::PROGRAM_SHADOWPASS &&
          !instanced_buffer_has_shadow_casters(bufi, num_instances)) {
        continue;
      }

      // The shadow pass has its own visibility set, the shadow draw filter,
      // and it is per instance. render_instanced can only draw a contiguous
      // run, so the casters are packed to the front of the gpu buffer and only
      // those get drawn. Without this the whole camera visible range lands in
      // the shadow map and the filter only ever skips a full buffer.
      const bool packShadowCasters =
        shadertype == gl::shader_program::PROGRAM_SHADOWPASS &&
        ::scene::shadow_draw_filter_active();

      if (packShadowCasters) {
        if (!m_skin_palette_instanced) {
          for (_size obi = m_max_instance_per_buffer * bufi;
               obi < m_max_instance_per_buffer * bufi + num_instances;
               obi++) {
            if (m_drawable_instances[obi] == NULL ||
                skip_shadow_caster_draw(m_drawable_instances[obi], shadertype)) {
              continue;
            }
            m_drawable_instances[obi]->update_basis();
            if (instance_needs_per_draw_setup(m_drawable_instances[obi])) {
              m_drawable_instances[obi]->on_instance_draw(last_bound_mat);
            }
          }
        }

        const _size shadowCount = pack_shadow_instances(bufi, num_instances);
        if (shadowCount == 0) {
          continue;
        }

        if (shadowCount == num_instances) {
          bind_instanced(bufi, !instanced_layout_bound); // (as they are)
        } else {
          bind_instanced_packed(bufi, shadowCount, !instanced_layout_bound);
        }
        instanced_layout_bound = true;

        m_drawable_type->render_instanced(locmatid, shadowCount);

        unbind_instanced(bufi, false);
        continue;
      }

#ifndef ENV_MODE_DEBUG // (the editor's picking and marks go through bind_instanced)
      // of many instances only those in view (the skinned ones find their
      // pose by their place in the buffer)
      if (seen != NULL && num_instances > 8 && !m_skin_palette_instanced && !m_is_skinned_drawable && culls_instances()) {
        const _size seenCount = pack_seen_instances(bufi, num_instances, *seen);
        if (seenCount == 0) {
          continue;
        }
        if (seenCount != cNPOS) {
          bind_instanced_packed(bufi, seenCount, !instanced_layout_bound);
          instanced_layout_bound = true;
          m_drawable_type->render_instanced(locmatid, seenCount);
          unbind_instanced(bufi, false);
          continue;
        }
      }
#endif

      // BIND
      bind_instanced(bufi, !instanced_layout_bound);
      instanced_layout_bound = true;

      // CALL ON INSTANCE DRAW
      if (call_on_instance_draw) {
        for (_size obi = m_max_instance_per_buffer * bufi;
             obi < m_max_instance_per_buffer * bufi + num_instances;
             obi++) {
          if (m_drawable_instances[obi] == NULL ||
              skip_shadow_caster_draw(m_drawable_instances[obi], shadertype)) {
            continue;
          }
          m_drawable_instances[obi]->on_instance_draw(last_bound_mat);
        }
      } else if (!m_skin_palette_instanced &&
                 (shadertype == gl::shader_program::PROGRAM_RENDERPASS ||
                  shadertype == gl::shader_program::PROGRAM_SHADOWPASS)) {
        for (_size obi = m_max_instance_per_buffer * bufi;
             obi < m_max_instance_per_buffer * bufi + num_instances;
             obi++) {
          if (m_drawable_instances[obi] == NULL ||
              skip_shadow_caster_draw(m_drawable_instances[obi], shadertype)) {
            continue;
          }
          m_drawable_instances[obi]->update_basis();
          if (instance_needs_per_draw_setup(m_drawable_instances[obi])) {
            m_drawable_instances[obi]->on_instance_draw(last_bound_mat);
          }
        }
      }

      // DRAW
      m_drawable_type->render_instanced(locmatid, num_instances);

      // UNBIND
      unbind_instanced(bufi, false);
    }

    if (instanced_layout_bound) {
      teardown_instanced_vertex_layout();
    }
    return;
  }

  // BIND
  m_drawable_type->bind();

  // DRAW
  if (last_bound_mat == NULL) {
    m_drawable_type->unbind();
    return;
  }

  gl::shader* matshad_ = last_bound_mat->m_shader;
  if (matshad_ == NULL) {
    m_drawable_type->unbind();
    return;
  }
  gl::shader_program* drawProg = matshad_->active_program();
  if (drawProg == NULL) {
    m_drawable_type->unbind();
    return;
  }
  drawProg->use();

  _size trpos_locat__ =
    drawProg->cached_uniform_loc(gl::UL_DRAW_TR_POS, "tr_pos");
  _size trrot_locat__ =
    drawProg->cached_uniform_loc(gl::UL_DRAW_TR_ROT, "tr_rot");
  _size trscl_locat__ =
    drawProg->cached_uniform_loc(gl::UL_DRAW_TR_SCL, "tr_scl");
  _size clipv_locat__ =
    drawProg->cached_uniform_loc(gl::UL_DRAW_CLIP, "clip_vec");
  _size paramsv_locat__ =
    drawProg->cached_uniform_loc(gl::UL_DRAW_PARAMS, "params");
#ifdef ENV_MODE_DEBUG
  _size edit_paramsv_locat__ =
    drawProg->cached_uniform_loc(gl::UL_DRAW_EDITOR_PARAMS, "editor_params");
#endif

  const bool decals = seen != NULL && ::scene::visual::effects::is_decal_drawable(m_drawable_type);
  for (_size obi = 0; obi < m_invisible_ptr; obi++) {
    if (m_drawable_instances[obi] == NULL ||
        skip_shadow_caster_draw(m_drawable_instances[obi], shadertype)) {
      continue;
    }
    if (shadertype == gl::shader_program::PROGRAM_RENDERPASS ||
        shadertype == gl::shader_program::PROGRAM_SHADOWPASS) {
      m_drawable_instances[obi]->update_basis();
    }

    ::scene::visual::drawable_instance::datactx& obj_ =
      m_instances_data_buffer[obi];

    if (decals) { // (a box of 2 across, scaled: none of it in view, nothing to draw)
      const math::mat3& s = obj_.m_scale;
      const float reach = math::sqrtf(s.e00 * s.e00 + s.e01 * s.e01 + s.e02 * s.e02 + s.e10 * s.e10 + s.e11 * s.e11 +
                                      s.e12 * s.e12 + s.e20 * s.e20 + s.e21 * s.e21 + s.e22 * s.e22);
      if (!seen->sees(obj_.m_pos, reach)) {
        continue;
      }
    }

#ifdef ENV_MODE_DEBUG
    const float editorStyleY= obj_.m_editor_params.y;
    const float editorPickSkip= obj_.m_editor_params.w;
    obj_.m_editor_params.x = last_bound_mat->id;
    obj_.m_editor_params.w = 0.0f;
    float styleY = editorStyleY;
    if (m_drawable_instances[obi]->ctx != NULL) {
      data::game_object* gobj_ = m_drawable_instances[obi]->ctx;
      obj_.m_editor_params.z = (float)gobj_->pick_scene_id();
      styleY = editor_highlight_style_y(gobj_, editorStyleY);
    }
    if (editorPickSkip > 0.5f) {
      obj_.m_editor_params.w = 1.0f;
    }
    obj_.m_editor_params.y = styleY;
#endif

    if (uniform_loc_valid(trpos_locat__)) {
      gl::shader::uniform3f(trpos_locat__, obj_.m_pos);
    }
    if (uniform_loc_valid(trrot_locat__)) {
      gl::shader::uniform4f(trrot_locat__, obj_.m_rot);
    }
    if (uniform_loc_valid(trscl_locat__)) {
      gl::shader::uniform9f(trscl_locat__, obj_.m_scale, false);
    }

    if (uniform_loc_valid(clipv_locat__)) {
      gl::shader::uniform4f(clipv_locat__, obj_.m_clip);
    }
    if (uniform_loc_valid(paramsv_locat__)) {
      gl::shader::uniform4f(paramsv_locat__, obj_.m_params);
    }
#ifdef ENV_MODE_DEBUG
    if (uniform_loc_valid(edit_paramsv_locat__)) {
      gl::shader::uniform4f(edit_paramsv_locat__, obj_.m_editor_params);
    }
#endif

    // set opacity factor
    // gl::shader::uniform1f(opac_locat__, 1.0f);

    // apply isotropic clip model
    // gl::shader::uniform4f(clipv_locat__, obj_.m_clip);
    if (call_on_instance_draw ||
        instance_needs_per_draw_setup(m_drawable_instances[obi])) {
      m_drawable_instances[obi]->on_instance_draw(last_bound_mat);
    }
    // draw
    m_drawable_type->render(locmatid);
  }

  // UNBIND
  m_drawable_type->unbind();
}

// binding/unbinding
void
drawlist::bind_instanced(const _size bufi, const bool setup_vertex_layout)
{
  if (!m_is_hw_instanced) {
    return;
  }
  m_drawable_type->bind();

  drawable_instances_buffer& buff_ = m_instances_buffers[bufi];

  const _size num_instances =
    (m_invisible_ptr > m_max_instance_per_buffer * (bufi + 1))
      ? m_max_instance_per_buffer
      : m_invisible_ptr - m_max_instance_per_buffer * bufi;
  const _size siz_drawable_inst = sizeof(drawable_instance::datactx);
  rend::context_ifc* ctx = rend::context();

  ctx->bind_buffer(rend::buffer_target::BUFTARGET_VERTEX, buff_.first);

  if (buff_.second) {
    for (_size obi = m_max_instance_per_buffer * bufi;
         obi < m_max_instance_per_buffer * bufi + num_instances;
         obi++) {
      if (m_drawable_instances[obi] == NULL) {
        continue;
      }

      ::scene::visual::drawable_instance::datactx& obj_ =
        m_instances_data_buffer[obi];

#ifdef ENV_MODE_DEBUG
      const float editorStyleY= obj_.m_editor_params.y;
      const float editorPickSkip= obj_.m_editor_params.w;
      obj_.m_editor_params.x = last_bound_mat->id;
      obj_.m_editor_params.w = 0.0f;
      float styleY = editorStyleY;
      if (m_drawable_instances[obi]->ctx != NULL) {
        data::game_object* gobj_ = m_drawable_instances[obi]->ctx;
        obj_.m_editor_params.z = (float)gobj_->pick_scene_id();
        styleY = editor_highlight_style_y(gobj_, editorStyleY);
      }
      if (editorPickSkip > 0.5f) {
        obj_.m_editor_params.w = 1.0f;
      }
      obj_.m_editor_params.y = styleY;
#endif
    }

    ctx->buffer_sub_data(
      rend::buffer_target::BUFTARGET_VERTEX,
      0,
      num_instances * siz_drawable_inst,
      &(m_instances_data_buffer.data()[m_max_instance_per_buffer * bufi]));

    buff_.second = false;
  }

  (void)setup_vertex_layout;
  setup_instanced_vertex_layout(bufi);
}

_size
drawlist::pack_shadow_instances(const _size bufi, const _size num_instances)
{
  const _size base = m_max_instance_per_buffer * bufi;
  if (m_shadow_pack.size() < num_instances) {
    m_shadow_pack.resize(num_instances, drawable_instance::datactx());
  }

  _size count = 0;
  for (_size obi = base; obi < base + num_instances; ++obi) {
    ::scene::visual::drawable_instance* inst = m_drawable_instances[obi];
    if (inst == NULL ||
        skip_shadow_caster_draw(inst, gl::shader_program::PROGRAM_SHADOWPASS)) {
      continue;
    }
    m_shadow_pack[count] = m_instances_data_buffer[obi];
    count++;
  }
  return count;
}

_size
drawlist::pack_seen_instances(const _size bufi, const _size num_instances, const view_volume& seen)
{
  math::vec3 lo, hi;
  if (!static_cast<::scene::visual::mesh*>(m_drawable_type)->local_box(lo, hi)) {
    return cNPOS;
  }
  const _size base = m_max_instance_per_buffer * bufi;
  const math::vec3 middle = (lo + hi) * 0.5f;
  const float size = (hi - lo).length();
  m_seen_instances.clear_size();
  for (_size obi = base; obi < base + num_instances; ++obi) {
    if (m_drawable_instances[obi] == NULL) {
      continue;
    }
    math::vec3 center;
    float radius = 0.0f;
    instance_ball(obi, middle, size, center, radius);
    if (seen.sees(center, radius)) {
      m_seen_instances.push_back({ seen.depth(center), obi });
    }
  }
  structs::sort(m_seen_instances, m_seen_sort_room, [](const seen_instance& a, const seen_instance& b) { return a.depth < b.depth; });
  if (m_shadow_pack.size() < num_instances) {
    m_shadow_pack.resize(num_instances, drawable_instance::datactx());
  }
  for (_size i = 0; i < m_seen_instances.size(); ++i) {
    m_shadow_pack[i] = m_instances_data_buffer[m_seen_instances[i].index];
  }
  return m_seen_instances.size();
}

void
drawlist::bind_instanced_packed(const _size bufi,
                                const _size count,
                                const bool setup_vertex_layout)
{
  if (!m_is_hw_instanced || count == 0) {
    return;
  }
  m_drawable_type->bind();

  drawable_instances_buffer& buff_ = m_instances_buffers[bufi];
  const _size siz_drawable_inst = sizeof(drawable_instance::datactx);
  rend::context_ifc* ctx = rend::context();

  ctx->bind_buffer(rend::buffer_target::BUFTARGET_VERTEX, buff_.first);
  ctx->buffer_sub_data(rend::buffer_target::BUFTARGET_VERTEX,
                       0,
                       count * siz_drawable_inst,
                       m_shadow_pack.data());
  // the buffer no longer mirrors m_instances_data_buffer, so the next camera
  // pass has to re-upload it
  buff_.second = true;

  (void)setup_vertex_layout;
  setup_instanced_vertex_layout(bufi);
}

void
drawlist::setup_instanced_vertex_layout(const _size bufi)
{
  // a mesh's vertex layout keeps what it reads: set once, until another list
  // of the same mesh, or another buffer of this one, wants it
  const _size mine = m_layout_id * 4096 + bufi;
  if (m_drawable_type->m_instance_layout == mine) {
    return;
  }
  m_drawable_type->m_instance_layout = mine;
  const _size num_drawable_attrs = m_drawable_type->m_num_attributes;
  const _size siz_drawable_inst = sizeof(drawable_instance::datactx);
  rend::context_ifc* ctx = rend::context();

#define mREND_INST_ATTR(loc, comps, member)                                     \
  ctx->enable_vertex_attrib_array(num_drawable_attrs + (loc));                   \
  ctx->vertex_attrib_pointer(num_drawable_attrs + (loc),                         \
                             (comps),                                            \
                             rend::attribute_type::ATTRTYPE_FLOAT,                          \
                             false,                                              \
                             (uint32)siz_drawable_inst,                          \
                             offsetof(drawable_instance::datactx, member));     \
  ctx->vertex_attrib_divisor(num_drawable_attrs + (loc), 1);

#define mREND_INST_ATTR_OFF(loc, comps, byteOff)                                 \
  ctx->enable_vertex_attrib_array(num_drawable_attrs + (loc));                   \
  ctx->vertex_attrib_pointer(num_drawable_attrs + (loc),                         \
                             (comps),                                            \
                             rend::attribute_type::ATTRTYPE_FLOAT,                          \
                             false,                                              \
                             (uint32)siz_drawable_inst,                          \
                             (byteOff));                                         \
  ctx->vertex_attrib_divisor(num_drawable_attrs + (loc), 1);

  mREND_INST_ATTR(drawable_instance::TR_POS, 3, m_pos);
  mREND_INST_ATTR(drawable_instance::TR_SCL0, 3, m_scale);
  mREND_INST_ATTR_OFF(drawable_instance::TR_SCL1,
                     3,
                     offsetof(drawable_instance::datactx, m_scale) +
                       sizeof(float) * 3);
  mREND_INST_ATTR_OFF(drawable_instance::TR_SCL2,
                     3,
                     offsetof(drawable_instance::datactx, m_scale) +
                       sizeof(float) * 6);
  mREND_INST_ATTR(drawable_instance::TR_ROT, 4, m_rot);
  mREND_INST_ATTR(drawable_instance::TR_CLIP, 4, m_clip);
  mREND_INST_ATTR(drawable_instance::TR_PARAMS, 4, m_params);
#ifdef ENV_MODE_DEBUG
  mREND_INST_ATTR(drawable_instance::TR_EDITOR_PARAMS, 4, m_editor_params);
#endif
#undef mREND_INST_ATTR
#undef mREND_INST_ATTR_OFF
}

void
drawlist::teardown_instanced_vertex_layout()
{
  if (!m_is_hw_instanced) {
    return;
  }

  rend::context()->bind_buffer(rend::buffer_target::BUFTARGET_VERTEX, 0);
  m_drawable_type->unbind();
}

void
drawlist::unbind_instanced(const _size bufi, const bool teardown_vertex_layout)
{
  (void)bufi;
  if (!m_is_hw_instanced) {
    return;
  }

  if (teardown_vertex_layout) {
    teardown_instanced_vertex_layout();
  }
}

bool
drawlist::instanced_buffer_has_shadow_casters(const _size bufi,
                                              const _size num_instances) const
{
  if (!::scene::shadow_draw_filter_active()) {
    return true;
  }

  for (_size obi = m_max_instance_per_buffer * bufi;
       obi < m_max_instance_per_buffer * bufi + num_instances;
       ++obi) {
    if (m_drawable_instances[obi] == NULL) {
      continue;
    }
    if (!skip_shadow_caster_draw(m_drawable_instances[obi],
                                 gl::shader_program::PROGRAM_SHADOWPASS)) {
      return true;
    }
  }
  return false;
}

const material_refs_list&
drawlist::material_refs() const
{
  ASSERT(m_drawable_type != NULL);
  if (m_override_materials != NULL) {
    return *m_override_materials;
  }
  return m_drawable_type->default_material_refs();
}

bool
drawlist::shader_uses_skin_palette(gl::shader_program* prog) const
{
  if (prog == NULL) {
    return false;
  }
  const uint32 loc = prog->get_uniform_locat("jointAnimTex");
  return loc != rend::consts::INVALID_INDEX && loc != (uint32)cNPOS32;
}

void
drawlist::upload_skin_palette_for_buffer(const _size bufi,
                                         const _size num_instances)
{
  if (!m_skin_palette_instanced || num_instances == 0) {
    return;
  }

  const int needed_slots =
    math::fmax(1, (int)m_invisible_ptr);
  if (!::scene::ensure_skin_palette_texture(m_skin_palette_texture,
                                          m_skin_palette_slot_capacity,
                                          m_skin_palette_layout_version,
                                          needed_slots)) {
    return;
  }

  const int tex_width = ::scene::SKIN_PALETTE_TEX_WIDTH;
  const int tex_height =
    m_skin_palette_slot_capacity * ::scene::SKIN_PALETTE_SLOT_HEIGHT;
  const size_t pixel_count =
    (size_t)tex_width * (size_t)tex_height * 4u;
  if (m_skin_palette_pixels.size() < pixel_count) {
    m_skin_palette_pixels.resize(pixel_count, 0.0f);
  }

  const _size obi_start = m_max_instance_per_buffer * bufi;
  const _size obi_end = obi_start + num_instances;
  for (_size obi = obi_start; obi < obi_end; ++obi) {
    if (m_drawable_instances[obi] == NULL) {
      continue;
    }

    ::scene::visual::mesh_instance* mesh_inst =
      mDYN_CAST(::scene::visual::mesh_instance*, m_drawable_instances[obi]);
    if (mesh_inst == NULL || mesh_inst->armature_ctl_instance.ref() == NULL) {
      continue;
    }

    const int slot = (int)obi;
    m_instances_data_buffer[obi].m_params.z = (float)slot;

    ::scene::armature_ctl_instance* ctl = mesh_inst->armature_ctl_instance.ref();
    const int joint_count = (int)ctl->joints_transforms.size();
    if (joint_count <= 0) {
      continue;
    }

    ::scene::upload_skin_palette_slot(m_skin_palette_pixels.data(),
                                    tex_width,
                                    slot,
                                    joint_count,
                                    ctl->joints_transforms.data());
  }

  if (m_skin_palette_texture != NULL) {
    const int slot_height = ::scene::SKIN_PALETTE_SLOT_HEIGHT;
    const int upload_y = (int)obi_start * slot_height;
    const int upload_h = (int)num_instances * slot_height;
    m_skin_palette_texture->upload_sub_image(0,
                                             upload_y,
                                             (uint32)tex_width,
                                             (uint32)upload_h,
                                             m_skin_palette_pixels.data() +
                                               (size_t)upload_y * (size_t)tex_width * 4u);
  }

  if (bufi < m_instances_buffers.size()) {
    m_instances_buffers[bufi].second = true;
  }
}

bool
drawlist::try_upload_skin_uniform_fast_path(gl::shader_program* prog,
                                            gl::shader* shader)
{
  if (prog == NULL || shader == NULL || m_invisible_ptr != 1) {
    return false;
  }

  ::scene::visual::drawable_instance* inst = m_drawable_instances[0];
  if (inst == NULL) {
    return false;
  }

  ::scene::visual::mesh_instance* mesh_inst =
    mDYN_CAST(::scene::visual::mesh_instance*, inst);
  if (mesh_inst == NULL || mesh_inst->armature_ctl_instance.ref() == NULL) {
    return false;
  }

  ::scene::armature_ctl_instance* ctl = mesh_inst->armature_ctl_instance.ref();
  const int joint_count = (int)ctl->joints_transforms.size();
  if (joint_count <= 0) {
    return false;
  }

  m_instances_data_buffer[0].m_params.z = 0.0f;
  return ::scene::upload_joint_transform_uniforms(
    prog, shader, ctl->joints_transforms.data(), joint_count);
}

void
drawlist::bind_skin_palette(gl::shader_program* prog)
{
  if (m_skin_palette_uniform_path) {
    return;
  }

  ::scene::bind_skin_palette_texture(prog,
                                   m_skin_palette_texture,
                                   SKIN_PALETTE_TEXTURE_UNIT);
}

} // namespace visual
} // namespace scene

#include "./drawlist_data_impl.h"
