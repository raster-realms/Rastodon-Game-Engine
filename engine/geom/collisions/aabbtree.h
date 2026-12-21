#ifndef ENGINE_GEOM_AABBTREE_H_
#define ENGINE_GEOM_AABBTREE_H_

#include "../../dll.h"
#include "../../platf.h"
#include "../boxes/aabb.h"
#include "../frustrum.h"
#include "../ray.h"
#include "./colliders/collider.h"

namespace geom {

class sphere;

class aabb_tree_node : public convex_tree_node
{
public:
  aabb_tree_node();
  aabb_tree_node(const aabb_tree_node& oth);
  ~aabb_tree_node();

  aabb_tree_node* parent;
  aabb_tree_node* children[2];
  bool childrenCrossed;

  geom::aabb aabb;
  geom::aabb data;

  inline bool is_leaf() const { return children[0] == NULL; }
  aabb_tree_node* get_sibling() const;

  void update_aabb(const float margin);

  void clear_childrenCrossed();
  void set_branch(aabb_tree_node* n0, aabb_tree_node* n1);
  void set_leaf(geom::aabb& data);
};

class aabb_tree : public geom::convex_tree_collider
{
public:
  static ENGINE_DATA float MARGIN;

  typedef structs::list<aabb_tree_node*> node_list;
  typedef structs::list<aabb_tree_node*> node_ref_list;

  aabb_tree(const bool isMeshCollider);
  aabb_tree(const aabb_tree& oth);
  virtual ~aabb_tree();

  // collider
  virtual geom::aabb aabound();
  virtual bool intersects(geom::collider* coll,
                          geom::collider* thiscont = NULL,
                          geom::collider* othcont = NULL);
  bool intersects(geom::aabb_tree* treecol,
                  geom::collider* thiscont = NULL,
                  geom::collider* othcont = NULL);

  bool intersect_root(const geom::aabb& aabb);
  bool intersects(geom::aabb* aabb,
                  node_ref_list* nodes = NULL,
                  const bool local = false);
  bool intersects(geom::frustrum* frustrum,
                  node_ref_list* nodes = NULL,
                  const bool local = false);
  bool intersects(geom::sphere* sphere,
                  node_ref_list* nodes = NULL,
                  const bool local = false);
  virtual bool raycast(const geom::ray& ray,
                       const geom::collider* self,
                       geom::raycast_res& res);

  // aabbtree
  void add(geom::collider* coll, bool checkIfAdded = false);
  void remove(geom::collider* coll);
  void clear();
  inline aabb_tree_node* root() const { return m_root; }

  virtual void force_update(const float dt);
  virtual void update(const float dt);

#ifdef ENV_MODE_DEBUG
  void debug_draw_bounding_boxes();
#endif

  void get_intersect_pairs();

  const node_list& nodes() const { return m_nodes; }

  bool flag_forceUpdate;

  mCLONEABLE_NULL(aabb_tree);

private:
  aabb_tree_node* allocate_node();
  void deallocate_node(aabb_tree_node* node);

  void insert_node(aabb_tree_node* node, aabb_tree_node** parent);
  void remove_node(aabb_tree_node* node);

  bool try_update_subtree_node(aabb_tree_node* node);

  void fill_invalid_nodes(aabb_tree_node* node, node_ref_list& invalidNodes);
  void switch_compute_pairs(aabb_tree_node* n0, aabb_tree_node* n1);
  void cross_children(aabb_tree_node* node);

  node_list m_nodes;
  node_ref_list m_invalidNodes;

  aabb_tree_node* m_root;
};

class container_tree : public geom::aabb_tree
{
public:
  container_tree();
};

} // namespace geom
#endif