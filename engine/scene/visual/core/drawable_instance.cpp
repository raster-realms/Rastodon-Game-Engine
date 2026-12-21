#include "./drawable_instance.h"

#include "../../../data/objects.h"
#include "../../../geom/transform.h"
#include "../../../macros.h"
#include "../../scene.h"
#include "./drawable.h"
#include "./drawlist.h"


namespace scene {
namespace visual {

drawlist_ref::requirements::requirements(::scene::visual::drawable* drawableType)
  : drawable_type(drawableType)
  , mat_refs_list(drawableType != NULL ? drawableType->default_material_refs()
                                       : material_refs_list())
{
}

drawlist_ref::requirements::requirements(::scene::visual::drawlist* drawList)
  : drawable_type(drawList != NULL ? drawList->drawable_type() : NULL)
  , mat_refs_list(drawList != NULL ? drawList->material_refs()
                                   : material_refs_list())
{
}

// structs::string DRAWABLEOBJECT::defaultDrawlistName= "default";

drawable_instance::drawable_instance()
  : data::component((uint32)data::component_type::COMP_DRAWABLE_INST)
  , m_drawable(NULL)
  , visible("visible", false, this)
  , drawlist("drawlist", drawlist_ref(), this)
{
}

drawable_instance::drawable_instance(::scene::visual::drawable& drwable)
  : data::component((uint32)data::component_type::COMP_DRAWABLE_INST)
  , m_drawable(&drwable)
  , visible("visible", false, this)
  , drawlist("drawlist", drawlist_ref(), this)
{
  ASSERT(m_drawable != NULL);
}

drawable_instance::drawable_instance(::scene::visual::drawlist& dlist)
  : data::component((uint32)data::component_type::COMP_DRAWABLE_INST)
  , m_drawable(dlist.m_drawable_type)
  , visible("visible", false, this)
  , drawlist("drawlist", drawlist_ref(&dlist), this)
{
  ASSERT(drawlist->ref != NULL);
  set_drawlist(drawlist->ref);
}

drawable_instance::drawable_instance(
  const ::scene::visual::drawable_instance& orig)
  : data::component((uint32)data::component_type::COMP_DRAWABLE_INST)
  , m_drawable(orig.m_drawable)
  , visible("visible", *orig.visible, this)
  , drawlist("drawlist", drawlist_ref(orig.drawlist->ref), this)
{
  // (no drawable in a billboard or a text label: a pool draws them)
  m_hidden = orig.m_hidden;
  // Copy drawlist requirements object from the original drawable.
  drawlist()->drawlist_requirements =
    orig.drawlist->drawlist_requirements != NULL
      ? new drawlist_ref::requirements(*orig.drawlist->drawlist_requirements)
      : NULL;
}

drawable_instance::~drawable_instance()
{
  unset_drawlist_internal();
}

void
drawable_instance::update_basis()
{
  if (ctx == NULL) {
    return;
  }
  geom::transform* gameObjTransform = ctx->transform().ref();
  if (gameObjTransform != NULL) {
    const math::basis basis = gameObjTransform->world();
#ifndef ENV_MODE_DEBUG
    // (where it was: nothing to send to the graphics card again)
    const ::scene::visual::drawlist* list = drawlist()->ref;
    const _size at = drawlist()->drawlist_index;
    if (list != NULL && at != cNPOS && at < list->m_instances_data_buffer.size() && list->instances()[at] == this) {
      const ::scene::visual::drawable_instance::datactx& now = list->m_instances_data_buffer[at];
      if (now.m_pos == basis.pos() && now.m_rot == basis.rot() && now.m_scale == basis.scale()) {
        return;
      }
    }
#endif
    ::scene::visual::drawable_instance::datactx* visDataObj = dataobj();
    if (visDataObj == NULL) {
      return;
    }
    visDataObj->set_from_basis(basis);
  }
}

void
drawable_instance::update(const float dt)
{
  update_basis();
  data::component::update(dt);
}
void
drawable_instance::paused_update()
{
  update_basis();
  data::component::paused_update();
}

drawable_instance::datactx*
drawable_instance::dataobj()
{
  ::scene::visual::drawlist* drawList = drawlist()->ref;
  const _size idx = drawlist->drawlist_index;
  if (drawList == NULL || idx == cNPOS ||
      idx >= drawList->m_instances_data_buffer.size()) {
    return NULL;
  }
  if (drawList->instances()[idx] != this) {
    return NULL;
  }
  drawList->update_instances_data(this);
  return &drawList->m_instances_data_buffer[idx];
}

// drawlist
void
drawable_instance::unset_drawlist_internal()
{
  ::scene::visual::drawlist* drawList = drawlist()->ref;
  if (drawList != NULL) {
    drawList->remove_instance(this);
  }
}

void
drawable_instance::set_drawlist_internal(::scene::visual::drawlist* dlist)
{
  // drawlist=
  unset_drawlist_internal();
  if (dlist != NULL) {
    dlist->add_instance(this);
    m_drawable = dlist->m_drawable_type;
  }
}

void
drawable_instance::on_instance_draw(::scene::visual::material* mat)
{
}

void
drawable_instance::on_property_changed(bool silent)
{
  update_drawlist();
}

void
drawable_instance::set_visibility_fast(bool isVisible)
{
  // Keep `visible` honest for a soft deleted object, otherwise the culling
  // latches it true and the show() on a later revive becomes a no-op.
  if (m_hidden || (isVisible && ctx != NULL && !ctx->is_alive())) {
    isVisible = false;
  }
  visible.val = isVisible;

  ::scene::visual::drawlist* dl = drawlist->ref;
  const _size idx = drawlist->drawlist_index;
  if (dl == NULL || idx == cNPOS || idx >= dl->size()) {
    return;
  }
  if (dl->instances()[idx] != this) {
    return;
  }
  dl->fix_instance_visibility(idx);

  if (isVisible && m_drawable != NULL &&
      m_drawable->get_drawable_type() ==
        ::scene::visual::drawable_type::DRAWTYPE_SKINNED_MESH &&
      dl != NULL && !dl->skin_palette_instanced()) {
    dl->call_on_instance_draw = true;
  }
}

void
drawable_instance::set_hidden(bool isHidden)
{
  m_hidden = isHidden;
  set_visibility(!isHidden);
  set_visibility_fast(!isHidden);
}

void
drawable_instance::set_drawlist(::scene::visual::drawlist* newDrawlist)
{
  drawlist.set(
    drawlist_ref(
      newDrawlist,
      /* Clear the per-instance drawlist requirements to save memory,
         because we have a drawlist set, which has all the info required. */
      NULL),
    true);
}

void
drawable_instance::update_drawlist()
{
  if (drawlist->ref != NULL && m_drawable != NULL &&
      m_drawable->get_drawable_type() ==
        ::scene::visual::drawable_type::DRAWTYPE_SKINNED_MESH) {
    if (!drawlist->ref->skin_palette_instanced()) {
      drawlist->ref->call_on_instance_draw = true;
    }
  }

  const bool isVisible = *visible;
  const _size drawListIndex = drawlist->drawlist_index;
  if (!isVisible && drawlist->ref != NULL && drawListIndex != cNPOS) {
    drawlist->ref->fix_instance_visibility(drawListIndex);
    return;
  }

  // Trigger the objects graph method to reconnect the drawable instance to a
  // drawlist.

  // Update drawlist.
  if (drawlist->ref == NULL) {
    if (ctx != NULL) {
      // TODO: This here is not cool! It will lead to side effects. Need to
      // think of something better.
      ctx->on_post_elem_changed();
    }
  } else if (/*drawlist->ref != NULL && */ drawListIndex == cNPOS) {
    set_drawlist_internal(drawlist->ref);
  }

  // ASSERT(drawlist->ref != NULL);
  if (drawlist->ref == NULL) {
    return;
  }

  // handle change in visibility
  drawlist->ref->fix_instance_visibility(drawlist->drawlist_index);
}

} // namespace visual
} // namespace scene

namespace data {

namespace json {

template<>
bool
parse<::scene::visual::drawlist_ref>(data::json::value* val,
                                   ::scene::visual::drawlist_ref* outp)
{
  // bool res = parse<data::g_id>(val, outp);
  // ASSERT(!res || outp->gtype == data::g_type::GTYPE_OBJECT);
  // return res;
  return true;
}

template<>
bool
to_json<::scene::visual::drawlist_ref>(::scene::visual::drawlist_ref& val,
                                     data::json::value* outp)
{
  return true;
}

}
}