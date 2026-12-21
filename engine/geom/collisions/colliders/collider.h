#ifndef ENGINE_GEOM_COLLIDER_H_
#define ENGINE_GEOM_COLLIDER_H_

#include "../../../conf.h"
#include "../../../math.h"
// #include "../contact.h"
#include "../../../data/objects.h"
#include "../../../physics/simulation.h"
#include "../../boxes/aabb.h"
#include "../raycastres.h"

namespace geom {

class collider;

class convex_tree_node;
class convex_tree_collider;

typedef structs::pair<geom::convex_tree_collider*, geom::convex_tree_node*>
  collider_tree_ref;

class collision_hndl
{
public:
  collision_hndl()
    : numcnt(0)
  {}
  virtual void on_collision(geom::collider*,
                            geom::collider*,
                            geom::collider*,
                            geom::collider*,
                            const math::vec3& rcont,
                            const math::vec3& norm,
                            const math::vec3& tang,
                            float depth) = 0;

protected:
  _size numcnt;
};

class collider : public data::component
{
public:
  // friend class collider_hndl;
  enum collider_type
  {
    TYPE_NONE,
    TYPE_PROXY,
    TYPE_CONVEX,
    TYPE_CONVEXTREE
  };
  //  physics::TObj obj_;
  //    void update_pos();

  collider();
  collider(const collider_type collType);
  collider(const collider_type collType, const math::basis& bas);
  collider(const collider& oth);

  virtual ~collider();

  // component
  virtual void paused_update();
  virtual void update(const float dt);

  virtual math::vec3 surf_normal(const math::vec3& locat);
  virtual math::basis surf_basis(const math::vec3& locat);

  virtual geom::aabb aabound() = 0;
  virtual bool intersects(collider* oth,
                          geom::collider* thiscont = NULL,
                          geom::collider* othcont = NULL) = 0;
  virtual bool raycast(const geom::ray& ray,
                       const geom::collider* self,
                       geom::raycast_res& res);

  void recurse_set_changed();
  void clear_tree_node_refs();

  // void update_trees();
  math::basis basis;           // world tranform
  math::basis local_transform; // relative to the game object

  bool is_changed;
  bool is_active;
  inline void activate() { is_active = true; }
  inline void deactivate() { is_active = false; }
  inline void set_active(bool state) { is_active = state; }
  // inline math::basis& basis() const { return m_basis; }
  // inline const math::vec3& scale() const { return m_scale; }
  // virtual void set_basis(const math::basis& basis, const math::vec3& scale);

  virtual math::vec3 clossest_point(const math::vec3& p);

  // virtual void end_collider_frame();

  // inline virtual void set_scale(const math::vec3& nscale) { m_scale = nscale;
  // }

  structs::list<collider_tree_ref> m_treeNodes;

  // inline const math::vec3& pos() const { return m_pos; }
  inline const collider_type type() const { return m_type; }
  void set_physEnt(physics::body* phys);

  /*inline const math::mat4 getWorldTransf() const {
    math::mat4 mat_= m_orient;
    mat_.setPos(m_pos);
    return mat_;
  }*/

  // math::vec3 m_pos;//position of model basis
  // math::mat4 m_orient;//orientation component of model basis
  // math::mat4 m_invOrient;//model-t-world orientation transform

  physics::body* physicsEntity;
  collision_hndl* collision_delegate;

  mCLONEABLE_BASE(geom::collider);
  void simple_update_collider();

  void update_collider(bool forceUpdate = false);

protected:
  collider_type m_type;
  // math::vec3 m_scale;

  void setTransforms(const math::basis& basis, const math::vec3& scale);
};

class proxy_collider : public collider
{
public:
  proxy_collider(geom::collider* original);
  proxy_collider(const geom::proxy_collider& oth);

  virtual math::vec3 surf_normal(const math::vec3& locat);

  inline geom::collider* original() const { return m_original; }
  virtual geom::aabb aabound();
  virtual bool intersects(collider* oth,
                          geom::collider* thiscont = NULL,
                          geom::collider* othcont = NULL);
  virtual bool raycast(const geom::ray& ray,
                       const geom::collider* self,
                       geom::raycast_res& res);

  mCLONEABLE(geom::proxy_collider);

protected:
  void transform_begin(bool& updated, math::basis& orig_, bool& orig_is_active);
  void transform_end(bool& updated, math::basis& orig_, bool& orig_is_active);
  geom::collider* m_original;
  bool m_originalTransformed;
};

class convex_collider : public collider
{
public:
  convex_collider();
  convex_collider(const math::basis& basis);
  convex_collider(const convex_collider& oth);
  virtual ~convex_collider();
  virtual math::vec3 support(const math::vec3& dir) const = 0;
  virtual bool intersects(collider* oth,
                          geom::collider* thiscont = NULL,
                          geom::collider* othcont = NULL);
};

class convex_tree_node
{
public:
  convex_tree_node();
  convex_tree_node(const convex_tree_node& oth);
  geom::collider* collider;
};

class convex_tree_collider : public collider
{
private:
  friend class collider;

public:
  convex_tree_collider(const bool isMeshCollider = false);
  convex_tree_collider(const math::basis& basis);
  virtual ~convex_tree_collider();

  virtual bool intersects(collider* oth,
                          geom::collider* thiscont = NULL,
                          geom::collider* othcont = NULL) = 0;

  inline bool isMeshCollider() { return m_isMeshCollider; }
  virtual void update(const float dt) = 0;
  virtual void force_update(const float dt) = 0;

  virtual void remove(geom::collider* coll) = 0;

protected:
  bool m_isMeshCollider; // if true, the convex tree serves as a mesh collider,
                         // containing the mesh triangles
  bool m_is_changed;
};
} // namespace geom
#endif