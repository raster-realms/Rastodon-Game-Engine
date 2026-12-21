#include "./transform.h"

namespace geom {

transform::transform(const math::basis& locbas,
                     const bool useparrot,
                     const bool useparscal)
  : data::component((uint32)data::component_type::COMP_TRANSFORM)

  , pos("pos", locbas.pos(), this)
  , rot("rot", locbas.rot(), this)
  , scale("scale", locbas.scale(), this)

  , m_use_parent_rot(useparrot)
  , m_use_parent_scale(useparscal)
  , m_is_updated(true)
  , m_is_changed_this_frame(false)
{
}

transform::transform(const transform& oth)
  : data::component((uint32)data::component_type::COMP_TRANSFORM)

  , pos("pos", *oth.pos, this)
  , rot("rot", *oth.rot, this)
  , scale("scale", *oth.scale, this)

  , m_use_parent_rot(oth.m_use_parent_rot)
  , m_use_parent_scale(oth.m_use_parent_scale)
  , m_is_updated(true)
  , m_is_changed_this_frame(false)
{
  recompute_transform(false);
}

math::mat4
transform::world_mat4() const
{
  math::mat4 worldTransf = math::mat4();
  worldTransf.setRot(m_world_basis.rot());
  worldTransf = worldTransf * m_world_basis.scale();
  worldTransf.setPos(m_world_basis.pos());
  return worldTransf;
}

math::mat4
transform::local_mat4() const
{
  math::mat4 localTransf = math::mat4();
  localTransf.setRot(*rot);
  localTransf = localTransf * (*scale);
  localTransf.setPos(*pos);
  return localTransf;
}

const void
transform::set_local(const math::mat4& trans)
{
  pos = trans.getPos();
  rot = trans.getRot();
  scale = trans.getScale();
  m_is_updated = true;
}

const void
transform::set_local(const math::basis& localbasis)
{
  pos = localbasis.pos();
  rot = localbasis.rot();
  scale = localbasis.scale();
  m_is_updated = true;
}

void
transform::set_world_pose(const math::vec3& worldPos,
                          const math::quat& worldRot)
{
  // (the scale stays)
  math::basis worldBas = refresh_world();
  worldBas.set_pos(worldPos);
  worldBas.set_rot(worldRot.normal());

  geom::transform* parentTr = NULL;
  if (ctx != NULL && ctx->parent() != NULL) {
    parentTr = ctx->parent()->transform().ref();
  }

  if (parentTr != NULL) {
    set_local(parentTr->refresh_world().inverse() * worldBas);
  } else {
    set_local(worldBas);
  }

  m_is_updated = true;
  recompute_transform(false);
}

void
transform::update(const float dt)
{
  recompute_transform(
    false); // why was it set to true, until this point (in game_object)
  data::component::update(dt);
}

void
transform::paused_update()
{
  recompute_transform(
    false); // why was it set to true, until this point (in game_object)
  data::component::paused_update();
}

void
transform::recompute_transform(bool recurse)
{
  m_is_changed_this_frame = false;
  if (!m_is_updated) {
    return;
  } // this causes the editor selection to fail at this point

  m_is_changed_this_frame = true;
  // TODO: maybe cache this ref later
  geom::transform* parent_transf = NULL;
  if (ctx != NULL) {
    data::game_object* obj_prnt = ctx->parent();
    if (obj_prnt != NULL && obj_prnt != NULL) {
      parent_transf = obj_prnt->transform().ref();
    }
  }
  math::basis locbas_ = local();
  if (parent_transf != NULL) {
    if (m_use_parent_rot && m_use_parent_scale) {
      m_world_basis = parent_transf->m_world_basis * locbas_;
      // m_world_basis.rescale(m_parent->m_world_basis.scale());
      goto finish_;
    }

    m_world_basis.set_pos(parent_transf->m_world_basis.pos() + (*pos));
    if (m_use_parent_rot) {
      m_world_basis.set_rot(parent_transf->m_world_basis.rot() * (*rot));
    }
    if (m_use_parent_scale) {
      math::basis res_ = parent_transf->m_world_basis * locbas_;
      m_world_basis.set_scale(res_.scale());
    }
  } else {
    m_world_basis = locbas_;
  }

finish_ : {
  if (ctx != NULL) {
    for (int chi = 0; chi < ctx->child_objects().size(); chi++) {
      data::game_object* obj_ = ctx->child_objects()[chi];
      if (obj_ == NULL || !obj_->is_alive()) {
        continue;
      }
      geom::transform* transf_ = obj_->transform().ref();
      if (transf_ != NULL) {
        transf_->m_is_updated = m_is_updated;
        if (recurse) {
          transf_->update(recurse);
        }
      }
    }
  }
  m_is_updated = false;
}
}

const math::basis&
transform::refresh_world()
{
  data::game_object* parentObj = ctx != NULL ? ctx->parent() : NULL;
  if (parentObj != NULL && parentObj->transform().ref() != NULL) {
    // recomputing a parent marks its children
    parentObj->transform()->refresh_world();
  }
  if (m_is_updated) {
    recompute_transform(false);
  }
  return m_world_basis;
}

void
transform::on_property_changed(bool silent)
{
  m_is_updated = true;
}
void
transform::to_json(data::json::object* changes_obj)
{
  component::to_json(changes_obj);
  // optimizations to save space

  if (*scale == math::mat3()) {
    if ((*changes_obj)["scale"].type() != data::json::value::TYPE_NIL) {
      (*changes_obj).map().remove("scale");
    }
  }

  if (*rot == math::quat()) {
    if ((*changes_obj)["rot"].type() != data::json::value::TYPE_NIL) {
      (*changes_obj).map().remove("rot");
    }
  }

  if (*pos == math::vec3()) {
    if ((*changes_obj)["pos"].type() != data::json::value::TYPE_NIL) {
      (*changes_obj).map().remove("pos");
    }
  }
}
void
transform::from_json(data::json::object* changes_obj)
{
  component::from_json(changes_obj);
}

} // namespace geom