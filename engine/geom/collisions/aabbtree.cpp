#include "./aabbtree.h"

#include "../../ext.h"
#include "../../scene/scenenode.h"
#include "../../scene/visual/debug/functions.h"
#include "./arbiter/arbiter.h"
#include "./colliders/collider.h"
#include "./raycastres.h"
#include "../sphere.h"

namespace geom {

aabb_tree_node::aabb_tree_node()
  : geom::convex_tree_node()
  , parent(NULL)
  , childrenCrossed(false)
{
  children[0] = NULL;
  children[1] = NULL;
}

aabb_tree_node::aabb_tree_node(const aabb_tree_node& oth)
  : convex_tree_node(oth)
  , parent(NULL)
  , data(oth.data)
  , childrenCrossed(false)
{
  children[0] = NULL;
  children[1] = NULL;
}

aabb_tree_node::~aabb_tree_node()
{
  aabb.treeNode = NULL;
}

// update aabb
void
aabb_tree_node::update_aabb(const float margin)
{
  if (is_leaf()) {
    geom::collider* coll_ = data.collider;

    data = data.collider->aabound(); // TODO: is this necessary
    aabb = geom::aabb(data);
    aabb.expand(math::vec3(margin)); // scale the leaf aabb a bit
    aabb.treeNode = this;
    aabb.collider = coll_;
  } else {
    aabb = children[0]->aabb + children[1]->aabb; // combine child aabbs
    aabb.collider = NULL;
  }
}

void
aabb_tree_node::clear_childrenCrossed()
{
  childrenCrossed = false;
  if (!is_leaf()) {
    if (children[0] != NULL)
      children[0]->clear_childrenCrossed();
    if (children[1] != NULL)
      children[1]->clear_childrenCrossed();
  }
}

// make branch node
void
aabb_tree_node::set_branch(aabb_tree_node* n0, aabb_tree_node* n1)
{
  n0->parent = this;
  n1->parent = this;

  children[0] = n0;
  children[1] = n1;
}

// make leaf node
void
aabb_tree_node::set_leaf(geom::aabb& data)
{
  this->data = data;

  children[0] = NULL;
  children[1] = NULL;
}

aabb_tree_node*
aabb_tree_node::get_sibling() const
{
  return (this == parent->children[0]) ? parent->children[1]
                                       : parent->children[0];
}

float aabb_tree::MARGIN = 0.01f;

aabb_tree::aabb_tree(const bool isMeshCollider)
  : geom::convex_tree_collider(isMeshCollider)
  , m_root(NULL)
  , flag_forceUpdate(false)
{
}

aabb_tree::aabb_tree(const aabb_tree& oth)
  : geom::convex_tree_collider(oth)
  , m_root(NULL)
  , flag_forceUpdate(false)
{
}

aabb_tree::~aabb_tree()
{
  clear();
}

// force update
void
aabb_tree::force_update(const float dt)
{
  flag_forceUpdate = true;
  update(dt);
  flag_forceUpdate = false;
}

#ifdef ENV_MODE_DEBUG
void
aabb_tree::debug_draw_bounding_boxes()
{
  for (int nodi = 0; nodi < m_nodes.size(); nodi++) {
    math::basis bas2;
    aabb_tree_node* nod = m_nodes[nodi];
    bas2.set_pos(nod->aabb.center());
    bas2.set_scale(math::mat3(nod->aabb.half_length()));
    if (nod == m_root)
      ::scene::visual::debug::draw_box(bas2, 1.0, true);
    else
      ::scene::visual::debug::draw_box(bas2, 1.0f, true, cCOLOR_BLUE);
  }
}
#endif

// update
void
aabb_tree::update(const float dt)
{
  if (flag_forceUpdate) {
    is_changed = true;
  }

  if (!is_changed) {
    return;
  }
  is_changed = false;
  if (m_root) {
    if (m_root->is_leaf()) {
      try_update_subtree_node(m_root);
      m_root->update_aabb(MARGIN);
    } else {
      // grab all invalid nodes - nodes that have their data aabbs otside of the
      // container aabbs
      m_invalidNodes.clear_size();

      fill_invalid_nodes(m_root, m_invalidNodes);

      // re-insert all invalid nodes
      for (int ni = 0; ni < m_invalidNodes.size(); ni++) {
        aabb_tree_node* node = m_invalidNodes[ni];
        // grab parent link
        // (pointer to the pointer that points to parent)
        aabb_tree_node* parent = node->parent;
        aabb_tree_node* sibling = node->get_sibling();
        aabb_tree_node** parentLink = (parent->parent != NULL)
                                      ? (parent == parent->parent->children[0]
                                           ? &parent->parent->children[0]
                                           : &parent->parent->children[1])
                                      : &m_root;

        // replace parent with sibling
        sibling->parent = (parent->parent != NULL)
                            ? parent->parent
                            : NULL; // root has null parent

        *parentLink = sibling;
        deallocate_node(parent);

        // re-insert node
        insert_node(node, &m_root);

        try_update_subtree_node(node);
        node->update_aabb(MARGIN);

        try_update_subtree_node(sibling);
        sibling->update_aabb(MARGIN);

        // try_update_subtree_node(sibling->parent);
        if (sibling->parent != NULL) {
          sibling->parent->update_aabb(MARGIN);
        }
        // node->collider.upda node->collider->is_changed = false;
      }
      // m_root->update_aabb(MARGIN);
      m_invalidNodes.clear_size();
    }
  }
}

bool
aabb_tree::try_update_subtree_node(aabb_tree_node* node)
{
  if (node == NULL) {
    return false;
  }
  geom::collider* coll_ = node->data.collider;
  if (coll_ != NULL) {
    if (coll_->type() == geom::collider::TYPE_CONVEXTREE) {
      geom::aabb_tree* treecoll_ = mDYN_CAST(geom::aabb_tree*, coll_);
      if (treecoll_ != NULL) {
        bool oldflag_ = treecoll_->flag_forceUpdate;
        treecoll_->flag_forceUpdate = flag_forceUpdate;
        treecoll_->update(0.0f);
        treecoll_->flag_forceUpdate = oldflag_;
      }
      // TODO: add handling for other types of trees
      return true;
    }
  }
  return false;
}

void
aabb_tree::fill_invalid_nodes(aabb_tree_node* node,
                             aabb_tree::node_ref_list& invalidNodes)
{
  if (node == NULL) {
    return;
  }
  if (node->is_leaf()) {
    // node->data = node->data.collider->aabound();

    // check if fat aabb doesn't contain the collider's aabb anymore
    if (flag_forceUpdate ||
        (node->collider != NULL &&
         node->collider->is_changed)) //|| !node->aabb.intersects(node->data))
    {
      invalidNodes.push_back(node);
    }
  } else {
    fill_invalid_nodes(node->children[0], invalidNodes);
    fill_invalid_nodes(node->children[1], invalidNodes);
  }
}

void
aabb_tree::get_intersect_pairs()
{
  // m_intersectPairs.empty();

  // early out
  if (!m_root || m_root->is_leaf())
    return; // m_intersectPairs;

  // clear Node::childrenCrossed flags
  m_root->clear_childrenCrossed();

  // base recursive call
  switch_compute_pairs(m_root->children[0], m_root->children[1]);

  return; // m_intersectPairs;
}

void
aabb_tree::cross_children(aabb_tree_node* node)
{
  if (!node->childrenCrossed) {
    switch_compute_pairs(node->children[0], node->children[1]);
    node->childrenCrossed = true;
  }
}

void
aabb_tree::switch_compute_pairs(aabb_tree_node* n0, aabb_tree_node* n1)
{
  if (n0->is_leaf()) {
    // 2 leaves
    if (n1->is_leaf()) {
      ASSERT(n0->data.collider != NULL);
      n0->data.collider->intersects(n1->data.collider);
    }
    // 1 branch, 1 leaf
    else {
      cross_children(n1);
      // if(n0->aabb.intersects(n1->aabb))//TODO: check if correct
      {
        switch_compute_pairs(n0, n1->children[0]);
        switch_compute_pairs(n0, n1->children[1]);
      }
    }
  } else {
    // 1 branch / 1 leaf
    if (n1->is_leaf()) {
      cross_children(n0);
      // if(n1->aabb.intersects(n0->aabb))//TODO: check if correct
      {
        switch_compute_pairs(n0->children[0], n1);
        switch_compute_pairs(n0->children[1], n1);
      }
    }
    // 2 branches
    else {
      cross_children(n0);
      cross_children(n1);
      // if(n0->aabb.intersects(n1->aabb))
      {
        // if(n0->children[0]->aabb.intersects(n1->aabb))
        {
          switch_compute_pairs(n0->children[0], n1->children[0]);
          switch_compute_pairs(n0->children[0], n1->children[1]);
        }
        // if(n0->children[1]->aabb.intersects(n1->aabb))
        {
          switch_compute_pairs(n0->children[1], n1->children[0]);
          switch_compute_pairs(n0->children[1], n1->children[1]);
        }
      }
    }
  }
}

void
aabb_tree::add(geom::collider* coll, bool checkIfAdded)
{
  if (checkIfAdded) {
    for (auto it = coll->m_treeNodes.begin(); it != coll->m_treeNodes.end();
         it++) {
      if (it->first == this) {
        return;
      }
    }
  }
  geom::aabb aabb_ = coll->aabound();
  if (m_root != NULL) {
    aabb_tree_node* node = allocate_node();
    node->collider = coll;
    coll->m_treeNodes.push_back(collider_tree_ref(this, node));
    node->set_leaf(aabb_);
    node->update_aabb(aabb_tree::MARGIN);
    insert_node(node, &m_root);
  } else // insert first(root) node
  {
    m_root = allocate_node();
    m_root->collider = coll;
    coll->m_treeNodes.push_back(collider_tree_ref(this, m_root));
    m_root->set_leaf(aabb_);
    m_root->update_aabb(aabb_tree::MARGIN);
  }
  recurse_set_changed();
}

void
aabb_tree::clear()
{
  for (int i = 0; i < m_nodes.size(); i++) {
    // unlink nodes
    if (m_nodes[i]->collider != NULL) {
      for (int j = 0; j < m_nodes[i]->collider->m_treeNodes.size(); j++) {
        if (m_nodes[i]->collider->m_treeNodes[j].first == this) {
          m_nodes[i]->collider->m_treeNodes[j].first = NULL;
          m_nodes[i]->collider->m_treeNodes[j].second = NULL;
        }
      }
    }
    mSAFE_DELETE(m_nodes[i]);
  }
  m_nodes.clear();
  m_invalidNodes.clear();

  m_root = NULL;
}

void
aabb_tree::remove(geom::collider* coll)
{
  ASSERT(coll != NULL);
  for (int fi = 0; fi < coll->m_treeNodes.size(); fi++) {
    structs::pair<geom::convex_tree_collider*, geom::convex_tree_node*>& tPair =
      coll->m_treeNodes[fi];
    if (tPair.first == NULL || tPair.second == NULL) {
      continue;
    }
    if (((aabb_tree*)tPair.first) == this) {
      aabb_tree_node* node = (aabb_tree_node*)(tPair.second);
      remove_node(node);
      tPair.first = NULL;
      tPair.second = NULL;
    }
  }
}

bool
aabb_tree::intersect_root(const geom::aabb& aabb)
{
  if (m_root == NULL)
    return false;
  return aabound().intersects(aabb);
}

geom::aabb
aabb_tree::aabound()
{
  geom::aabb temp_ = (m_root == NULL) ? aabb() : m_root->aabb;
  temp_ = temp_ * basis.scale();
  temp_ = temp_ * basis.rot();
  temp_.translate(basis.pos());
  temp_.collider = this;
  return temp_;
}

bool
aabb_tree::intersects(geom::collider* coll,
                     geom::collider* thiscont,
                     geom::collider* othcont)
{
  if (!is_active) {
    return false;
  }
  // math::mat4 transf_glob= m_orient;

  ASSERT(coll != NULL);
  bool succ_ = false;

  // geom::collider* temp_= this;
  geom::collider* contac_ =
    (m_isMeshCollider && thiscont == NULL)
      ? this
      : thiscont; // if the tree is a mesh tree, that the collider is the
                  // mesh, not the triangles

  if (coll == NULL)
    return false;
  geom::aabb_tree* aabbtree_ = mDYN_CAST(geom::aabb_tree*, coll);
  if (aabbtree_ != NULL) {
    succ_ = this->intersects(aabbtree_, contac_, othcont);
  } else if (coll->type() == collider_type::TYPE_PROXY) {
    succ_ = coll->intersects(this, othcont, contac_);
  } else {
    math::basis orig__ = coll->basis;
    // math::vec3 scale__= coll->scale();
    math::basis spec_ =
      basis.inverse() *
      orig__; // math::basis(basis.invrot()*(basis.scale().inverse()*(orig__.pos()-
              // basis.pos())), basis.invrot()*orig__.rot(),
              // basis.scale().inverse()*orig__.scale());
    coll->basis = spec_; // basis.inverse()*orig__;
    // coll->set_basis(m_basis.inverse()*orig__,
    // m_scale.inverse()*scale__);//*math::vec3(1.0f/m_scale.x,1.0f/m_scale.y,1.0f/m_scale.z));

    geom::aabb collaab = coll->aabound();

    structs::list<aabb_tree_node*> query;
    // query.clear();

    if (m_root != NULL) {
      query.push_back(m_root);
    }
    int maxDepth = m_nodes.size();
    int ki = 0;
    while (query.size() > 0 && ki < maxDepth) {
      ASSERT(ki < maxDepth);
      aabb_tree_node* node = query.peek_back();
      query.pop_back();
      if (node->is_leaf()) {
        if (node->data.collider != coll) {
          math::basis orig_a = node->data.collider->basis;
          // math::vec3 scale_= node->data.collider->scale();
          node->data.collider->basis = basis * orig_a;
          // math::basis(basis.scale()*(basis.pos()+
          // (basis.rot()*(orig_a.pos()))), basis.rot()*orig_a.rot(),
          // basis.scale()*orig_a.scale());
          coll->basis = orig__; //, scale__);

          if (node->data.collider->intersects(coll, contac_, othcont)) {
            succ_ = true;
            // ::scene::visual::debug::draw_box(node->data.collider->basis, 2.0f,
            // cCOLOR_BLUE);
          } else {
            // ::scene::visual::debug::draw_box(node->data.collider->basis, 2.0f,
            // cCOLOR_BLACK);
          }

          node->data.collider->basis = orig_a;
          // node->data.collider->set_basis(orig_, scale_);
          coll->basis = spec_; // basis.inverse()*orig__;
          // coll->set_basis(m_basis.inverse()*orig__,
          // m_scale.inverse()*scale__);
        }
      } else {
        // geom::aabb temp_= node->children[0]->aabb;
        // temp_.scale(m_scale);
        // temp_= temp_*m_orient;
        // temp_.translate(m_pos);
        if (collaab.intersects(node->children[0]->aabb))
          query.push_back(node->children[0]);

        // temp_= node->children[1]->aabb;
        // temp_.scale(m_scale);
        // temp_= temp_*m_orient;
        // temp_.translate(m_pos);
        if (collaab.intersects(node->children[1]->aabb))
          query.push_back(node->children[1]);
      }
      ki++;
    }

    coll->basis = orig__;
    // coll->set_basis(orig__, scale__);
  }
  return succ_;
}

// TODO: Do the inverse transform stuff on the input aabb instead
bool
aabb_tree::intersects(geom::aabb* aabb,
                     node_ref_list* nodes,
                     const bool local /* local - are from the same tree*/)
{
  if (aabb == NULL) {
    return false;
  }
  ASSERT(aabb != NULL);

  if (!is_active) {
    return false;
  }

  structs::list<aabb_tree_node*> query;
  // query.clear();

  if (m_root != NULL)
    query.push_back(m_root);
  int maxDepth = m_nodes.size();
  int ki = 0;
  bool succ_ = false;
  while (query.size() > 0 && ki < maxDepth) {
    aabb_tree_node* node = query.peek_back();
    query.pop_back();
    if (node->is_leaf()) {
      geom::aabb temp_ = node->aabb;
      if (!local) {
        temp_ = temp_ * basis.scale();
        temp_ = temp_ * basis.rot();
        temp_.translate(basis.pos());
      }
      if (temp_.intersects(*aabb)) {
        if (nodes != NULL)
          nodes->push_back(node);
        succ_ = true;
      }
    } else {
      geom::aabb temp_ = node->children[0]->aabb;
      if (!local) {
        temp_ = temp_ * basis.scale();
        temp_ = temp_ * basis.rot();
        temp_.translate(basis.pos());
      }
      if (temp_.intersects(*aabb))
        query.push_back(node->children[0]);

      temp_ = node->children[1]->aabb;
      if (!local) {
        temp_ = temp_ * basis.scale();
        temp_ = temp_ * basis.rot();
        temp_.translate(basis.pos());
      }
      if (temp_.intersects(*aabb))
        query.push_back(node->children[1]);
    }
    ki++;
  }
  return succ_;
}

bool
aabb_tree::intersects(geom::frustrum* frustrum,
                     node_ref_list* nodes,
                     const bool local)
{
  if (frustrum == NULL) {
    return false;
  }
  ASSERT(frustrum != NULL);
  if (!is_active) {
    return false;
  }

  structs::list<aabb_tree_node*> query;
  // query.clear();

  if (m_root != NULL)
    query.push_back(m_root);
  int maxDepth = m_nodes.size();
  int ki = 0;
  bool succ_ = false;

  geom::frustrum frust_ = (!local) ? (*frustrum) / basis : *frustrum;

  while (query.size() > 0 && ki < maxDepth) {
    aabb_tree_node* node = query.peek_back();
    query.pop_back();
    if (node->is_leaf()) {
      if ((node->data).collider != NULL &&
          (node->data).collider->type() == collider_type::TYPE_CONVEXTREE) {
        geom::aabb_tree* treecol_ =
          mDYN_CAST(geom::aabb_tree*, node->data.collider);
        if (treecol_ != NULL) {
          if (treecol_->intersects(&frust_, nodes, local)) {
            succ_ = true;
          }
        }
      } else {
        geom::aabb temp_ = node->data;

        if (geom::collisions::arbiter::intersects(frust_, temp_)) {
          if (nodes != NULL)
            nodes->push_back(node);
          succ_ = true;
        }
      }
    } else {
      geom::aabb temp_ = node->children[0]->aabb;

      if (geom::collisions::arbiter::intersects(frust_, temp_)) {
        query.push_back(node->children[0]); // temp_.intersects(*aabb))
      }

      temp_ = node->children[1]->aabb;

      if (geom::collisions::arbiter::intersects(frust_, temp_)) {
        query.push_back(node->children[1]); // temp_.intersects(*aabb))
      }
    }
    ki++;
  }
  return succ_;
}

bool
aabb_tree::intersects(geom::sphere* sphere,
                     node_ref_list* nodes,
                     const bool local)
{
  if (sphere == NULL || !is_active) {
    return false;
  }

  structs::list<aabb_tree_node*> query;
  if (m_root != NULL) {
    query.push_back(m_root);
  }

  geom::sphere sph_ = *sphere;

  int maxDepth = m_nodes.size();
  int ki = 0;
  bool succ_ = false;

  while (query.size() > 0 && ki < maxDepth) {
    aabb_tree_node* node = query.peek_back();
    query.pop_back();
    if (node->is_leaf()) {
      if ((node->data).collider != NULL &&
          (node->data).collider->type() == collider_type::TYPE_CONVEXTREE) {
        geom::aabb_tree* treecol_ =
          mDYN_CAST(geom::aabb_tree*, node->data.collider);
        if (treecol_ != NULL) {
          if (treecol_->intersects(&sph_, nodes, local)) {
            succ_ = true;
          }
        }
      } else {
        geom::aabb temp_ = node->data;
        if (geom::collisions::arbiter::intersects(temp_, sph_)) {
          if (nodes != NULL) {
            nodes->push_back(node);
          }
          succ_ = true;
        }
      }
    } else {
      geom::aabb temp_ = node->children[0]->aabb;
      if (geom::collisions::arbiter::intersects(temp_, sph_)) {
        query.push_back(node->children[0]);
      }

      temp_ = node->children[1]->aabb;
      if (geom::collisions::arbiter::intersects(temp_, sph_)) {
        query.push_back(node->children[1]);
      }
    }
    ki++;
  }
  return succ_;
}

bool
aabb_tree::intersects(geom::aabb_tree* treecol,
                     geom::collider* thiscont,
                     geom::collider* othcont)
{
  ASSERT(treecol != NULL);
  if (treecol == NULL) {
    return false;
  }
  if (!is_active) {
    return false;
  }

  // geom::collider* temp_this= this;
  geom::collider* contac_this = (m_isMeshCollider && thiscont == NULL)
                                  ? this
                                  : thiscont; // this is a mesh tree
  // geom::collider* temp_oth= treecol;
  geom::collider* contac_oth = (!treecol->m_isMeshCollider && othcont == NULL)
                                 ? treecol
                                 : othcont; // treecol is a mesh tree

  // determine, which is the bigger collider
  bool treeColBigger = treecol->aabound().volume() > aabound().volume();
  geom::aabb_tree& bigger = treeColBigger ? *treecol : *this;
  geom::aabb_tree& smaller = treeColBigger ? *this : *treecol;

  geom::collider* bgCont = treeColBigger ? contac_oth : contac_this;
  geom::collider* smCont = treeColBigger ? contac_this : contac_oth;

  // intersect smaller root with bigger
  node_ref_list bigNodes;
  geom::aabb smBound = smaller.aabound();
  // smBound.scale(smaller.scale());
  // smBound= smBound*m_orient;
  // smBound.translate(smaller.pos());
  bigger.intersects(&smBound, &bigNodes);

  // for each of the bigger aabb colliders, intersect with the small tree
  ASSERT(bigNodes.size() <=
         500); // stuff will get slower for over a hundred collisions;
  bool succ_ = false;
  if (bigNodes.size() >= 500) {
    return false;
  }
  for (int bi = 0; bi < bigNodes.size(); bi++) {
    aabb_tree_node& node_ = *bigNodes[bi];
    math::basis orig_ = node_.data.collider->basis;
    // math::vec3 scale_= node_.data.collider->scale();
    node_.data.collider->basis =
      bigger.basis *
      orig_; // set_basis(bigger.basis()*orig_, bigger.scale()*scale_);

    if (smaller.intersects(node_.data.collider, smCont, bgCont))
      succ_ = true;
    node_.data.collider->basis = orig_;
    // node_.data.collider->set_basis(orig_, scale_);
  }

  if (!succ_)
    return false;

  return true;
}

aabb_tree_node*
aabb_tree::allocate_node()
{
  aabb_tree_node* node_ = *m_nodes.push_back(new aabb_tree_node());
  return node_;
}

void
aabb_tree::deallocate_node(aabb_tree_node* node)
{
  m_nodes.remove(m_nodes.find(node));
}

void
aabb_tree::insert_node(aabb_tree_node* node, aabb_tree_node** parent)
{
  aabb_tree_node* p = *parent;
  if (p->is_leaf()) {
    // parent is leaf, simply split
    aabb_tree_node* newParent = allocate_node();
    newParent->parent = p->parent;
    newParent->set_branch(node, p);
    *parent = newParent;
    p->update_aabb(aabb_tree::MARGIN);
    node->update_aabb(aabb_tree::MARGIN);
  } else {
    // parent is branch, compute volume differences
    // between pre-insert and post-insert
    ASSERT(p->children[0] != NULL && p->children[1] != NULL);
    const aabb& aabb0 = p->children[0]->aabb;
    const aabb& aabb1 = p->children[1]->aabb;
    aabb f_ = (aabb0 + node->aabb);
    aabb f_2 = (aabb1 + node->aabb);
    const float volumeDiff0 = f_.volume() - aabb0.volume();
    const float volumeDiff1 = f_2.volume() - aabb1.volume();

    // insert to the child that gives less volume increase
    if (volumeDiff0 < volumeDiff1)
      insert_node(node, &p->children[0]);
    else
      insert_node(node, &p->children[1]);
  }

  // update parent aabb
  //(propagates back up the recursion stack)
  (*parent)->update_aabb(aabb_tree::MARGIN);
}

void
aabb_tree::remove_node(aabb_tree_node* node)
{
  ASSERT(m_nodes.size() >
         0); // This method should be called, only on non-empty trees.
  if (m_nodes.size() == 0) {
    return;
  }
  // replace parent with sibling, remove parent node
  aabb_tree_node* parent = node->parent;
  if (parent != NULL) // node is not root
  {
    aabb_tree_node* sibling = node->get_sibling();
    if (parent->parent != NULL) // if there's a grandparent
    {
      // update links
      sibling->parent = parent->parent;
      (parent == parent->parent->children[0] ? parent->parent->children[0]
                                             : parent->parent->children[1]) =
        sibling;
    } else // no grandparent
    {
      // make sibling root
      aabb_tree_node* sibling = node->get_sibling();
      m_root = sibling;
      sibling->parent = NULL;
    }
    deallocate_node(node);
    deallocate_node(parent);
  } else // node is root
  {
    m_root = NULL;
    deallocate_node(node);
  }
}

bool
aabb_tree::raycast(const geom::ray& ray,
                  const geom::collider* self,
                  geom::raycast_res& res)
{
  bool succ_;
  // res.reset();//reset with invalid result
  if (!is_active) {
    return false;
  }

  structs::list<aabb_tree_node*> query;
  // query.clear();

  if (m_root == NULL) {
    return false;
  }
  query.push_back(m_root);

  int maxDepth = m_nodes.size();
  int ki = 0;

  geom::raycast_res test_res = geom::raycast_res();
  geom::raycast_res smallest_res = geom::raycast_res();
  // the caller's res.distance is the farthest hit wanted (reset: unlimited);
  // nodes that start beyond the nearest hit so far are skipped, so a short
  // ray doesn't walk every box along its line
  smallest_res.distance = res.distance;

  geom::ray ray_in_tree = ray / basis;

  while (query.size() > 0 && ki <= maxDepth) {
    aabb_tree_node* node = query.peek_back();
    query.pop_back();
    if (node->is_leaf()) {
      geom::aabb temp_ = node->data;
      ASSERT(node->data.collider != NULL);
      // math::basis orig_= node->data.collider->basis;
      // math::vec3 scale_= node->data.collider->scale();
      const geom::collider* sss = node->data.collider;
      if (sss != self) {
        // node->data.collider->basis= basis*orig_;
        // node->data.collider->basis= orig_;//, m_scale*scale_);
        bool ggg = node->data.collider->raycast(ray_in_tree, sss, test_res);
        if (ggg && test_res.distance < smallest_res.distance &&
            test_res.distance > cEPS_E5) {
          smallest_res.distance = test_res.distance;
          smallest_res.normal = test_res.normal;
          smallest_res.mcoll = test_res.mcoll;
          smallest_res.triangle = test_res.triangle;

          smallest_res.coll =
            (m_isMeshCollider)
              ? this
              : test_res.coll; // overide collider reference, if this is a
                               // mesh collider tree
        }
        // node->data.collider->basis= orig_;//, scale_);
      }
    } else {
      float dist_;
      math::vec3 norm_;

      // test agains first child
      geom::aabb temp_ = node->children[0]->aabb;
      if (temp_.intersects(ray_in_tree, dist_, norm_) && dist_ <= smallest_res.distance) {
        query.push_back(node->children[0]);
      }

      // test agains second child
      temp_ = node->children[1]->aabb;
      if (temp_.intersects(ray_in_tree, dist_, norm_) && dist_ <= smallest_res.distance) {
        query.push_back(node->children[1]);
      }
    }
    ki++;
  }

  if (smallest_res.distance < res.distance) {
    res.distance = smallest_res.distance;
    res.normal = smallest_res.normal;
    res.coll = smallest_res.coll;
    res.mcoll = smallest_res.mcoll;
    res.triangle = smallest_res.triangle;
    return true;
  }
  return false;
}

container_tree::container_tree()
  : geom::aabb_tree(false)
{
}

} // namespace geom