#ifndef ENGINE_SCENE_VISUAL_DRAWLIST_H_
#define ENGINE_SCENE_VISUAL_DRAWLIST_H_

#include "../../../dll.h"
#include "../../../ext.h"
#include "../../../gl.h"
#include "./drawable.h"
#include "./drawable_instance.h"
#include "./material.h"

namespace gl {
class texture;
}

namespace scene {
namespace visual {

class drawable;

typedef structs::pair<rend::BufferHandle, bool> drawable_instances_buffer;

// what a camera sees: planes round it in its view space (x, y, z their
// normals, w), a point inside is on the positive side of each
struct view_volume
{
  math::mat4 view;
  math::vec4 planes[5];
  float lengths[5]; // of their normals

  view_volume(const math::mat4& view, const math::mat4& projection);
  bool sees(const math::vec3& center, float radius) const;
  // how far ahead of the camera
  float depth(const math::vec3& at) const;
};

class drawlist
{
  friend class drawable_instance;

protected:
  static ENGINE_DATA ::scene::visual::material* last_bound_mat;
  static ENGINE_DATA gl::shader_program* last_bound_prog;
  // an instance set uniforms or textures of its own since the last material was bound
  static ENGINE_DATA bool last_bound_touched;

public:
  // static _size generate_hash(_size drwblid, _size matid);

  drawlist(drawable* drawtype,
           ::scene::scene* scn,
           /*material* mat,*/ _size maxNumInstancesPerBuffer = 64,
           const material_refs_list* overrideMaterials = NULL);
  virtual ~drawlist();

  // binding & drawing
  // (seen: only the instances in view, NULL: all of them)
  virtual void draw(const gl::shader_program::program_type rendertype,
                    const _size locmatid,
                    const view_volume* seen = NULL);
  // nothing of it can be seen there: a mesh (not a skinned one), its few
  // instances all outside. nearest: how far off the nearest of them begins
  // (0 for what isn't looked at)
  bool is_out_of_view(const view_volume& seen, float& nearest);

  void bind_material(gl::shader_program::program_type shadertype,
                     const _size locmatid,
                     gl::shader*& shaderRefOut
                     //,
  );

  // - [ ] The drawlist might fail to be created if some, or all of the
  // materials don't meet the set_hw_instancing construction option. It should
  // ASSERT for now. We will need proper errors later on, I believe.
  // - [ ] The is_instanced should work, only if all materials have the
  // hw_isntanced shader set.

  // material overrides for the drawable materials

  const material_refs_list& material_refs() const;
  // the material of a part of the drawable, the last one for parts over the list
  ::scene::visual::material* get_drawlist_material(const _size& locatmatid);

  inline void clear()
  {
    m_instances_data_buffer.clear();
    for (int i = 0; i < m_drawable_instances.size(); i++) {
      if (m_drawable_instances[i] != NULL) {
        // Assign a new drawable list ref with requirements for construction,
        // taken from the configuration of the current drawlist.
        m_drawable_instances[i]->drawlist()->ref = NULL;
        m_drawable_instances[i]->drawlist()->drawlist_index = cNPOS;
        /*m_drawable_instances[i]->drawlist()->set_requirements(
          new drawlist_ref::requirements(this));*/
      }
    }
    m_drawable_instances.clear();
  }

  inline void reset()
  {
    m_instances_data_buffer.clear();
    for (int i = 0; i < m_drawable_instances.size(); i++) {
      if (m_drawable_instances[i] != NULL) {
        // TODO: This seems to be awfully slow. Need to revise this function.
        m_drawable_instances[i]->drawlist()->ref = NULL;
        m_drawable_instances[i]->drawlist()->drawlist_index = cNPOS;
        /*m_drawable_instances[i]->drawlist()->set_requirements(
          new drawlist_ref::requirements(this));*/
      }
    }
    m_drawable_instances.clear();

    m_invisible_ptr = 0;
    // call_on_instance_draw = false;
    // try_resize();
    m_drawable_instances.resize(1 * m_max_instance_per_buffer, NULL);
    m_instances_data_buffer.resize(1 * m_max_instance_per_buffer,
                                   drawable_instance::datactx());
  }

  // drawable & material
  inline drawable* drawable_type() const { return m_drawable_type; }
  // inline const material* material() const { return m_material; }

  // instances
  inline const structs::list<drawable_instance*>& instances() const
  {
    return m_drawable_instances;
  }

  // hardware instancing
  inline const bool is_hw_instanced() const
  {
    return m_is_hw_instanced;
  } // is hardware instanced

  void remove_instance(::scene::visual::drawable_instance* inst);
  void add_instance(
    ::scene::visual::drawable_instance* inst,
    const drawable_instance::datactx& data = drawable_instance::datactx());

  // size
  inline const _size size() const { return m_drawable_instances.size(); }
  inline const _size size_visible() const { return m_invisible_ptr; }
  inline const _size capacity() const
  {
    return m_drawable_instances.capacity();
  }

  inline _size get_instance_data_buffer_index(
    const ::scene::visual::drawable_instance* caller)
  {
    if (caller == NULL) {
      return cNPOS;
    }
    const _size callerDrawlistIndex = caller->drawlist->drawlist_index;
    ASSERT(m_is_hw_instanced && callerDrawlistIndex != cNPOS);
    _size buffi_ = callerDrawlistIndex / m_max_instance_per_buffer;
    // a hidden instance past the visible ones can sit beyond the buffers made
    // so far; its data is uploaded when its buffer is made
    if (buffi_ >= m_instances_buffers.size()) {
      return cNPOS;
    }
    return buffi_;
  }

  inline void update_instances_data(
    const ::scene::visual::drawable_instance* caller)
  {
    if (!m_is_hw_instanced) {
      return;
    }
    _size bufi = get_instance_data_buffer_index(caller);
    if (bufi == cNPOS)
      return;
    m_instances_buffers[bufi].second = true;
  } //_size i, const drawable_instance::datactx& newdata);

  inline static void reset_drawing()
  {
    last_bound_mat = NULL;
    last_bound_prog = NULL;
  }

  static void begin_skin_palette_frame();

  bool call_on_instance_draw;
  bool skin_palette_instanced() const { return m_skin_palette_instanced; }

  ::scene::scene* owning_scene() const { return m_scene; }

protected:
  void bind_instanced(const _size bufi, const bool setup_vertex_layout = true);
  void bind_instanced_packed(const _size bufi,
                             const _size count,
                             const bool setup_vertex_layout = true);
  _size pack_shadow_instances(const _size bufi, const _size num_instances);
  // those in view, the nearest first
  _size pack_seen_instances(const _size bufi, const _size num_instances, const view_volume& seen);
  // a ball round an instance, middle and size: of the drawable's box
  void instance_ball(const _size i, const math::vec3& middle, const float size, math::vec3& center, float& radius);
  bool culls_instances() const;
  void unbind_instanced(const _size bufi, const bool teardown_vertex_layout = true);
  void setup_instanced_vertex_layout(const _size bufi);
  void teardown_instanced_vertex_layout();
  bool instanced_buffer_has_shadow_casters(const _size bufi,
                                           const _size num_instances) const;
  void upload_skin_palette_for_buffer(const _size bufi, const _size num_instances);
  bool try_upload_skin_uniform_fast_path(gl::shader_program* prog,
                                         gl::shader* shader);
  void bind_skin_palette(gl::shader_program* prog);
  bool shader_uses_skin_palette(gl::shader_program* prog) const;

  void swap_instances(_size a, _size b);
  void fix_instance_visibility(_size i);

  void add_instances_buffer();
  void try_resize();

  inline void set_hw_instanced(bool val)
  {
    const ::scene::visual::material_refs_list& matRefs = material_refs();
    for (int i = 0; i < matRefs.size(); ++i) {
      ::scene::visual::material* mat = matRefs[i].as_material();
      if (mat == NULL) {
        continue;
      }
      if (mat->is_for_instanced_rendering(m_is_skinned_drawable) != val) {
        break; // TODO: Need to finish the frawable instance drawlist
               // requirements class.
        ASSERT(false);
        platf::log("All materials in a drawlist must have hw instanced "
                   "shaders, in order to create a hw instanced drawlist.",
                   platf::log_type::FATAL);
      }
    }

    m_is_hw_instanced = val;
    if (m_is_hw_instanced && m_instances_buffers.size() == 0) {
      add_instances_buffer();
    }
  }

  ::scene::visual::drawable* m_drawable_type;
  ::scene::scene* m_scene;

  // hardware instancing
  bool m_is_hw_instanced;
  bool m_is_skinned_drawable;
  bool m_told_no_material = false; // (bind_material)
  bool m_skin_palette_instanced;
  unsigned int m_skin_palette_upload_gen;
  bool m_skin_palette_uniform_path;
  _size m_max_instance_per_buffer;
  gl::texture* m_skin_palette_texture;
  int m_skin_palette_slot_capacity;
  structs::list<float> m_skin_palette_pixels;
  int m_skin_palette_layout_version;
  // hw vbos
  structs::list<drawable_instances_buffer> m_instances_buffers;

  _size m_layout_id; // (its own among all the drawlists there have been)

  // instances data
  _size m_invisible_ptr;
  structs::list<drawable_instance::datactx> m_instances_data_buffer;
  // scratch slab, holds the shadow casters, or what is in view, of one buffer packed together
  structs::list<drawable_instance::datactx> m_shadow_pack;
  // scratch: which of a buffer are in view, and how far off
  struct seen_instance
  {
    float depth;
    _size index;
  };
  structs::list<seen_instance> m_seen_instances;
  structs::list<seen_instance> m_seen_sort_room;
  structs::list<drawable_instance*> m_drawable_instances;

  // Reference to a list of materials, that overrides the default material refs
  // list of the drawable. This can be assigned only upon construction, and
  // cannot be changed through the exploitation of the drawlist. The owner is
  // the drawlist!
  const ::scene::visual::material_refs_list* m_override_materials;
};

} // namespace visual
} // namespace scene
#endif