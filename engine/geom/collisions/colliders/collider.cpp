#include "./collider.h"

// #include "../../../3rdparty/vurtun_gjk/gjk.h"

#include "../../../physics.h"
#include "./gjk/gjk.h"

#ifdef ENV_MODE_DEBUG
#include "../../../scene/visual/debug/functions.h"
#endif

#include "../../../scene/visual/debug/functions.h"
#include "../../transform.h"
#include "./collres.h"

namespace geom {

collider::collider()
  : data::component((uint32)data::component_type::COMP_COLLIDER)
  , m_type(collider_type::TYPE_NONE)
  //, m_pos(math::vec3(0.0f))
  , basis(math::basis())
  , collision_delegate(NULL)
  , physicsEntity(NULL)
  , is_changed(true)
  , is_active(true)
{}
collider::collider(const collider_type collType)
  : data::component((uint32)data::component_type::COMP_COLLIDER)
  , m_type(collType)
  //, m_pos(math::vec3(0.0f))
  , basis(math::basis())
  , local_transform(math::basis())
  , collision_delegate(NULL)
  , physicsEntity(NULL)
  , is_changed(true)
  , is_active(true)
{}
collider::collider(const collider_type collType, const math::basis& bas)
  : data::component((uint32)data::component_type::COMP_COLLIDER)
  , m_type(collType)
  , basis(bas)
  , local_transform(bas)
  //, m_pos(math::vec3(0.0f))
  , collision_delegate(NULL)
  , physicsEntity(NULL)
  , is_changed(true)
  , is_active(true)
{}
collider::collider(const collider& oth)
  : data::component((uint32)data::component_type::COMP_COLLIDER)
  , m_type(oth.m_type)
  , basis(oth.basis)
  , local_transform(oth.local_transform)
  //, m_pos(oth.m_pos)
  , collision_delegate(oth.collision_delegate)
  , physicsEntity(NULL)
  , is_changed(true)
  , is_active(oth.is_active)
  , m_treeNodes()
{}
void
collider::clear_tree_node_refs()
{
  m_treeNodes.clear();
}
collider::~collider()
{
  physicsEntity = NULL;

  // Delete collider nodes in container trees.
  for (int i = 0; i < m_treeNodes.size(); i++) {
    if (m_treeNodes[i].first != NULL) {
      m_treeNodes[i].first->remove(this);
    }
  }
}

void
collider::recurse_set_changed()
{
  is_changed = true;

  // mark container trees as changes
  for (int i = 0; i < m_treeNodes.size(); i++) {
    // ASSERT(m_treeNodes[i].first != NULL);
    if (m_treeNodes[i].first == NULL) {
      continue;
    }
    if (m_treeNodes[i].first->is_changed) {
      continue;
    }
    // m_treeNodes[i].first->is_changed= true;
    m_treeNodes[i].first->recurse_set_changed();
  }
}

void
collider::simple_update_collider()
{
  if (ctx == NULL) {
    return;
  }

  geom::transform* transf = ctx->transform().ref();
  if (transf->is_changed()) {
    basis = transf->world();
  }
}

void
collider::update_collider(bool forceUpdate)
{
  if (!is_active) {
    return;
  }
  if (ctx == NULL) {
    return;
  }

  geom::transform* transf = ctx->transform().ref();
  if (forceUpdate || transf->is_changed()) {
    basis = transf->world() * local_transform;

    // mark collider trees as changes
    recurse_set_changed();
  }
}

void
collider::paused_update()
{
  update_collider();
  data::component::paused_update();
}

void
collider::update(const float dt)
{
  update_collider();
  data::component::update(dt);
}

void
collider::set_physEnt(physics::body* phys)
{
  physicsEntity = phys;
  if (physicsEntity != NULL) {
    physicsEntity->ctx = this->ctx;
  }
}

math::vec3
collider::clossest_point(const math::vec3& p)
{
  return p;
}

math::vec3
collider::surf_normal(const math::vec3& locat)
{
  ASSERT(false);
  return cGLOBAL_VEC_UP;
}

math::basis
collider::surf_basis(const math::vec3& locat)
{
  return math::basis(surf_normal(locat));
}

bool
collider::raycast(const geom::ray& ray,
                  const geom::collider* self,
                  geom::raycast_res& res)
{
  // ASSERT(false);
  res.reset();
  return false;
}

// NOTE: do not call often
/*void collider::update_trees()
{
  for(int i= 0; i<m_treeNodes.size(); i++)
  {
    m_treeNodes[i].first->update(physics::clock::global.dt);
  }
}*/

// proxy collider
proxy_collider::proxy_collider(geom::collider* original)
  : collider(geom::collider::TYPE_PROXY)
  , m_original(original)
  , m_originalTransformed(false)
{
  ASSERT(m_original != NULL);
}

proxy_collider::proxy_collider(const geom::proxy_collider& oth)
  : collider(oth)
  , m_original(oth.m_original)
  , m_originalTransformed(false)
{
  ASSERT(m_original != NULL);
  ASSERT(!oth.m_originalTransformed);
}

// the old switcheroo
void
proxy_collider::transform_begin(bool& updated,
                               math::basis& orig_,
                               bool& orig_is_active)
{
  if (m_original == NULL || m_originalTransformed) {
    return;
  }
  m_original->basis = basis * orig_;
  m_original->is_active = this->is_active;
  updated = true;
  orig_is_active = m_original->is_active;
  m_original->is_active = is_active;
  m_originalTransformed = true;
}
void
proxy_collider::transform_end(bool& updated,
                             math::basis& orig_,
                             bool& orig_is_active)
{
  if (!updated || m_original == NULL) {
    return;
  }
  m_original->basis = orig_;
  m_originalTransformed = false;
  m_original->is_active = orig_is_active;
  updated = false;
}

math::vec3
proxy_collider::surf_normal(const math::vec3& locat)
{
  if (m_original == NULL) {
    return math::vec3(0.0f, 1.0f, 0.0f);
  }

  bool updated_ = false;
  bool orig_is_active_ = false;
  math::basis orig_ = m_original->basis;

  transform_begin(updated_, orig_, orig_is_active_);
  math::vec3 temp_ = m_original->surf_normal(locat);
  transform_end(updated_, orig_, orig_is_active_);

  return temp_;
}

geom::aabb
proxy_collider::aabound()
{
  geom::aabb temp_;
  temp_.collider = this;
  if (m_original == NULL) {
    return temp_;
  }

  bool updated_ = false;
  bool orig_is_active_ = false;
  math::basis orig_ = m_original->basis;

  transform_begin(updated_, orig_, orig_is_active_);
  temp_ = m_original->aabound();
  transform_end(updated_, orig_, orig_is_active_);

  temp_.collider = this;
  return temp_;
}

bool
proxy_collider::intersects(collider* oth,
                          geom::collider* thiscont,
                          geom::collider* othcont)
{
  if (!is_active || m_original == NULL) {
    return false;
  }
  geom::collider* temp_ = this;
  geom::collider* contec_ = (thiscont == NULL) ? temp_ : thiscont;

  bool updated_ = false;
  bool orig_is_active_ = false;
  math::basis orig_ = m_original->basis;

  transform_begin(updated_, orig_, orig_is_active_);
  bool res_ = m_original->intersects(oth, contec_, othcont);
  transform_end(updated_, orig_, orig_is_active_);

  return res_;
}

#ifdef ENV_MODE_DEBUG
void
debug_draw_contact(physics::contact cont)
{
  ::scene::visual::debug::draw_vec(
    cont.WR - cont.ra, cont.WR, 2.0, false, cCOLOR_RED);
  ::scene::visual::debug::draw_vec(
    cont.WR - cont.rb, cont.WR, 2.0, false, cCOLOR_RED);
  //}

  ::scene::visual::debug::draw_vec(
    cont.WR, cont.WR + cont.N * cont.penetr, 2.0, false, cCOLOR_WHITE);
}
#endif

bool
proxy_collider::raycast(const geom::ray& ray,
                       const geom::collider* self,
                       geom::raycast_res& res)
{
  res.reset();
  if (!is_active) {
    return false;
  }

  if (m_original == NULL) {
    return false;
  }

  bool updated_ = false;
  bool orig_is_active_ = false;
  math::basis orig_ = m_original->basis;

  transform_begin(updated_, orig_, orig_is_active_);
  bool res_ = m_original->raycast(ray, self, res);
  transform_end(updated_, orig_, orig_is_active_);

  if (res_ == true && res.coll == m_original) {
    res.coll = this;
  }

  return res_;
}

// convex collider
convex_collider::convex_collider()
  : collider(collider::TYPE_CONVEX)
{}
convex_collider::convex_collider(const math::basis& basis)
  : collider(collider::TYPE_CONVEX, basis)
{}
convex_collider::convex_collider(const convex_collider& oth)
  : collider(oth)
{}
convex_collider::~convex_collider() {}

bool
convex_collider::intersects(collider* oth,
                           geom::collider* thiscont,
                           geom::collider* othcont)
{
  ASSERT(oth != NULL);
  if (oth == NULL) {
    return false;
  }
  if (!is_active) {
    return false;
  }

  if (oth->type() == collider_type::TYPE_CONVEX) {
    convex_collider* conva = mSTAT_CAST(convex_collider*, this);
    convex_collider* convb = mSTAT_CAST(convex_collider*, oth);

    geom::gjk::simplex testSimplex;
    uint32 supportPointNextUniqueId = 0;

    geom::gjk::contact_basic_data contactData;

    contactData.colliders[0] = conva;
    // contactData.collisionVolumeNodes[0] = nodeA;
    contactData.colliders[1] = convb;
    // contactData.collisionVolumeNodes[1] = nodeB;

    // conva->update_pos();
    // convb->update_pos();

    // if(conva->obj_.geom == NULL || convb->obj_.geom == NULL) return false;

    // int numc= dCollide(conva->obj_.geom, convb->obj_.geom, 8,
    // &contact[0].geom, sizeof(dContact));

    /*if(numc > 0)
    {
      int a=3;
    }*/

    if (this->physicsEntity != NULL && oth->physicsEntity != NULL) {
      // TODO: Simplify this alot!
      bool conda =
        (this->physicsEntity->type == physics::body::DYNAMIC &&
         this->physicsEntity->sleepState != physics::body::ZZZ_SLEEPING);
      bool condb =
        (oth->physicsEntity->type == physics::body::DYNAMIC &&
         oth->physicsEntity->sleepState != physics::body::ZZZ_SLEEPING);

      bool _condaa =
        (this->physicsEntity->type != physics::body::DYNAMIC ||
         this->physicsEntity->sleepState == physics::body::ZZZ_SLEEPING);
      bool _condbb =
        (oth->physicsEntity->type != physics::body::DYNAMIC ||
         oth->physicsEntity->sleepState == physics::body::ZZZ_SLEEPING);

      physics::world* pw = this->physicsEntity->world;
      if (pw != NULL && pw->allow_cont == true && this->physicsEntity &&
          this->physicsEntity->shapes.size() > 0 && oth->physicsEntity &&
          oth->physicsEntity->shapes.size() > 0 &&
          ((conda && condb) || (_condaa && condb) || (_condbb && conda))) {
        bool res_ = pw->narrowphase->getContacts(this->physicsEntity,
                                                 oth->physicsEntity,
                                                 pw,
                                                 &pw->contacts,
                                                 &pw->frictionEquations,
                                                 NULL);
        return res_;
        // if()
        // return false;
      }
    }

    bool gjk_ = geom::gjk::perform_gjk_intersection_test(
      &testSimplex, &contactData, &supportPointNextUniqueId);
    if (gjk_) // || epa_)
    {
      bool epa_ = geom::gjk::perform_epa_manifold_extraction(
        &testSimplex, &contactData, &supportPointNextUniqueId);
      if (epa_) {
        if (thiscont == NULL) {
          thiscont = this;
        }
        if (othcont == NULL) {
          othcont = oth;
        }

        geom::collision_result collres;
        collres.pos = contactData.point;
        collres.penetration = math::fabs(contactData.penetration);
        collres.normal = contactData.normal;
        collres.tangent = contactData.tangent;
        collres.this_coll = thiscont;
        collres.this_micro_coll = this;
        collres.oth_coll = othcont;
        collres.oth_micro_coll = oth;

        /*
        ::scene::visual::debug::draw_line(
            collres.pos, collres.pos - collres.normal * collres.penetration,
            3.0f, true, cCOLOR_GREEN);
        */

        if (thiscont->ctx != NULL) {
          thiscont->ctx->on_collision(collres);
          /*thiscont->collision_delegate->on_collision(
                  thiscont, othcont, this, oth, contactData.point,
                  -contactData.normal, contactData.tangent, penetr_);
          */
        }
        if (othcont->ctx != NULL) {
          collres.normal = -collres.normal;
          collres.oth_coll = thiscont;
          collres.oth_micro_coll = this;
          collres.this_coll = othcont;
          collres.this_micro_coll = oth;
          othcont->ctx->on_collision(collres);
          /*
          othcont->collision_delegate->on_collision(
              othcont, thiscont, oth, this, contactData.point,
              contactData.normal, contactData.tangent, penetr_);
          */
        }

        return true;
        /*
        math::vec3 clospnt = thiscont->physicsEntity ? contactData.point -
        thiscont->physicsEntity->mc.r[0]: cVEC_ZERO; math::vec3 clospntoth =
        othcont->physicsEntity ? contactData.point -
        othcont->physicsEntity->mc.r[0] : cVEC_ZERO;

        geom::obb* box0= mDYN_CAST(geom::obb*, this);
        geom::obb* box1= mDYN_CAST(geom::obb*, oth);
        if(box0 != NULL && box1 != NULL)
        {
          physics::contact clone__= physics::contact(
                contactData.point
              , contactData.normal
              , contactData.tangent
              , contactData.penetration//,
        (this->clossest_point(contactData.point) -
        oth->clossest_point(contactData.point)).length()//penetr_*0.5 ,
        clospnt , clospntoth
            );
          math::vec3 conta_pnt [20];
          int numcont=0;
          //clone__.N*=-1;
          physics::calculateHitPoint(box0, box1, clone__.penetr, clone__.N,
        &conta_pnt[0], &numcont); for(int i= 0; i< numcont; i++)
          {
            //clone__= contactuu;
            clone__.WR= conta_pnt[i];
            clone__.ra= conta_pnt[i]-box0->basis.pos();
            clone__.rb= conta_pnt[i]-box1->basis.pos();
            physics::add_collision(thiscont, othcont, thiscont->physicsEntity,
        othcont->physicsEntity, clone__); debug_draw_contact(clone__);
          }
        }
        else
        {
        physics::add_collision(
            thiscont
          , othcont
          , thiscont->physicsEntity
          , othcont->physicsEntity
          , physics::contact(
                contactData.point
              , contactData.normal
              , contactData.tangent
              , contactData.penetration//,
        (this->clossest_point(contactData.point) -
        oth->clossest_point(contactData.point)).length()//penetr_*0.5 ,
        clospnt , clospntoth
            )
          );

        }
        #ifdef ENV_MODE_DEBUG
          geom::triangle* tringl= mDYN_CAST(geom::triangle*, this);
          if(tringl != NULL)
          {
            ::scene::visual::debug::draw_triangle(tringl->va().r(),
        tringl->vb().r(), tringl->vc().r(), this->basis, 2.0, cCOLOR_RED);
          }
          geom::triangle* othtringl= mDYN_CAST(geom::triangle*, oth);
          if(othtringl != NULL)
          {
            ::scene::visual::debug::draw_triangle(othtringl->va().r(),
        othtringl->vb().r(), othtringl->vc().r(), oth->basis, 2.0,
        cCOLOR_RED);
          }
        #endif


        //TODO: restore collision delegates
        if (thiscont->collision_delegate != NULL)
        {
          thiscont->collision_delegate->on_collision(thiscont, othcont, this,
        oth, contactData.point, -contactData.normal, contactData.tangent,
        penetr_);
        }
        if (othcont->collision_delegate != NULL)
        {
          othcont->collision_delegate->on_collision(othcont, thiscont, oth,
        this, contactData.point, contactData.normal, contactData.tangent,
        penetr_);
        }
        */
      }
    }
    return false;
  } else if (oth->type() == collider_type::TYPE_CONVEXTREE) {
    geom::collider* temp_ = this;
    geom::collider* contec_ = (thiscont == NULL) ? temp_ : thiscont;

    return oth->intersects(this, othcont, contec_);
  } else if (oth->type() == collider_type::TYPE_PROXY) {
    geom::collider* temp_ = this;
    geom::collider* contec_ = (thiscont == NULL) ? temp_ : thiscont;

    return oth->intersects(this, othcont, contec_);
  }

  return false;
}

// convex tree collider
convex_tree_node::convex_tree_node()
  : collider(NULL)
{}
convex_tree_node::convex_tree_node(const convex_tree_node& oth)
  : collider(oth.collider)
{}
convex_tree_collider::~convex_tree_collider() {}

convex_tree_collider::convex_tree_collider(const bool isMeshCollider)
  : collider(collider::TYPE_CONVEXTREE)
  , m_isMeshCollider(isMeshCollider)
{}
convex_tree_collider::convex_tree_collider(const math::basis& basis)
  : collider(collider::TYPE_CONVEXTREE, basis)
{}

} // namespace geom