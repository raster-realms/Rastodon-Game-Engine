#ifndef ENGINE_SCENE_VISUAL_DRAWABLEOBJECT_H_
#define ENGINE_SCENE_VISUAL_DRAWABLEOBJECT_H_

#include "../../../ext.h"
#include "../../../gl.h"
#include "../../scenenode.h"
#include "./material.h"

namespace data {
class component;
}

namespace scene {
namespace visual {

class drawable;
class drawlist;

// A reference to a drawlist
class drawlist_ref
{
public:
  // The objects graph will choose the appropriate drawlist, following the
  // requirements object, if the reference is not set.
  class requirements
  {
  public:
    requirements(::scene::visual::drawable* drawableType = NULL);
    requirements(::scene::visual::drawlist* drawList = NULL);

    requirements(const drawlist_ref::requirements& oth)
      : drawable_type(oth.drawable_type)
      , mat_refs_list(oth.mat_refs_list)
    {
    }

    ::scene::visual::drawable* drawable_type;
    material_refs_list mat_refs_list;

    inline bool operator==(const drawlist_ref::requirements& oth) const
    {
      return drawable_type == oth.drawable_type &&
             mat_refs_list.has_equal_elements_with(oth.mat_refs_list);
    }

    inline bool operator!=(const drawlist_ref::requirements& oth) const
    {
      return !((*this) == oth);
    }
  };

public:
  drawlist_ref(::scene::visual::drawlist* drawlistRef = NULL,
               drawlist_ref::requirements* requirmentsObj = NULL)
    : ref(drawlistRef)
    , drawlist_requirements(requirmentsObj)
    , drawlist_index(cNPOS)
  {
  }

  drawlist_ref(const drawlist_ref& oth)
    : ref(oth.ref)
    , drawlist_requirements(
        oth.drawlist_requirements != NULL
          ? new drawlist_ref::requirements(*oth.drawlist_requirements)
          : NULL)
    , drawlist_index(cNPOS)
  {
  }

  virtual ~drawlist_ref()
  {
    // Delete the requirements object
    set_requirements(NULL);
  }

  inline bool operator==(const drawlist_ref& oth) const
  {
    return (ref == oth.ref) ||
           (ref == NULL && oth.ref == NULL &&
            (*drawlist_requirements) == (*oth.drawlist_requirements));
  }
  inline bool operator!=(const drawlist_ref& oth) const
  {
    return !((*this) == oth);
  }

  ::scene::visual::drawlist* ref;
  // The drawlist ref is the owner of the requirements object
  drawlist_ref::requirements* drawlist_requirements;

  _size drawlist_index;

  // The drawlist ref object becomes the owner of the requirements object.
  inline void set_requirements(drawlist_ref::requirements* newReq)
  {
    mSAFE_DELETE(drawlist_requirements);
    drawlist_requirements = newReq;
  }
  // private:
};

class drawable_instance : public data::component
{
public:
  friend class drawable;
  friend class drawlist;

  enum instance_attr
  {
    // instanced attributes
    TR_POS,
    TR_SCL0,
    TR_SCL1,
    TR_SCL2,
    TR_ROT,
    TR_CLIP,
    TR_PARAMS
#ifdef ENV_MODE_DEBUG
    ,
    TR_EDITOR_PARAMS
#endif
    ,
    INST_ATTR_SIZE
  };

  class datactx
  {
  public:
    datactx(const math::vec3& p = cVEC_ZERO,
            const math::quat& q = math::quat(),
            const math::mat3& s = math::mat3(cVEC_ONE),
            const math::vec4& par = cVEC4_ZERO)
      : m_pos(p)
      , m_rot(q)
      , m_scale(s)
      , m_params(par)
#ifdef ENV_MODE_DEBUG
      , m_editor_params(cVEC4_ZERO)
#endif
    {
    }
    datactx(const datactx& oth)
      : m_pos(oth.m_pos)
      , m_rot(oth.m_rot)
      , m_scale(oth.m_scale)
      , m_params(oth.m_params)
#ifdef ENV_MODE_DEBUG
      , m_editor_params(oth.m_editor_params)
#endif
    {
    }
    math::vec3 m_pos;
    math::mat3 m_scale;
    math::quat m_rot;
    math::vec4 m_clip;
    math::vec4 m_params;
#ifdef ENV_MODE_DEBUG
    math::vec4 m_editor_params;
#endif

    // how an editor marks it (0: not at all); only drawn with debug
    inline void set_highlight(const float style)
    {
#ifdef ENV_MODE_DEBUG
      m_editor_params.y = style;
#else
      (void)style;
#endif
    }

    inline void set_from_basis(const math::basis& bas)
    {
      m_pos = bas.pos();
      m_rot = bas.rot();
      m_scale = bas.scale();
    }
    inline math::basis to_basis() { return math::basis(m_pos, m_rot, m_scale); }
  };

  drawable_instance();
  drawable_instance(::scene::visual::drawable& drwable);
  drawable_instance(::scene::visual::drawlist& drwlist);
  drawable_instance(const ::scene::visual::drawable_instance& orig);
  virtual ~drawable_instance();

  virtual void update(const float dt);
  virtual void paused_update();

  // drawlist
  // inline ::scene::visual::drawlist* drawlist() { return m_drawlist; }
  inline ::scene::visual::drawable* drawable() { return m_drawable; }

  // interface
  virtual void on_instance_draw(::scene::visual::material* mat);

  // visibility
  inline void set_visibility(bool isVisible)
  {
    visible.set(isVisible && !m_hidden);
  }
  void set_visibility_fast(bool isVisible);

  inline void show() { set_visibility(true); }
  inline void hide() { set_visibility(false); }

  inline bool is_visible() { return *visible; }

  // Switched off until it is switched on again, whatever the culling and the
  // shadow passes show and hide in between.
  void set_hidden(bool isHidden);
  inline bool is_hidden() const { return m_hidden; }

  virtual void update_basis();

  datactx* dataobj();

  mCLONEABLE(drawable_instance);

  // (setting either one puts the instance in its drawlist again)
  data::watched<bool, drawable_instance> visible;
  data::watched<drawlist_ref, drawable_instance> drawlist;
  void value_changed() { update_drawlist(); }

  // kept out of shadow maps: an object the game hides for good (a collider
  // stand-in, say) must not be shown for a shadow pass, nor be tested for one
  bool no_shadow_cast = false;
  // the shadow pass that last listed it (see light_culling), so listing is
  // a flag check instead of a search
  unsigned int shadow_track_stamp = 0;
  // the caster lists of the light that last listed it (light::m_caster_stamp)
  unsigned int caster_stamp = 0;
  // the shadow draw that last asked whether to draw it, and the answer
  unsigned int shadow_draw_stamp = 0;
  bool shadow_drawn = false;
  // its bounding sphere in the world for the shadows, and what it was worked
  // out from (a mesh that stands still keeps it)
  const ::scene::visual::drawable* caster_sphere_of = NULL;
  _size caster_sphere_shape = 0;
  math::basis caster_sphere_at;
  math::vec4 caster_sphere;
  // drawn into a sun's baked world shadow map although it has no object
  // (the billboard pool: its trees, turned to the sun)
  bool sun_bake_caster = false;

  void set_drawlist(::scene::visual::drawlist* drawlist);

  void update_drawlist();

protected:
  bool m_hidden = false;
  // ::scene::visual::drawlist* m_drawlist;
  ::scene::visual::drawable* m_drawable;
  // datactx* m_datactx;

  void unset_drawlist_internal();
  void set_drawlist_internal(::scene::visual::drawlist* drawlist);
};

} // namespace visual
} // namespace scene
#endif
