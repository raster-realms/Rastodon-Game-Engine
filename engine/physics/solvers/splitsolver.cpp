// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "./splitsolver.h"

namespace physics {

namespace {

_size
resolveBodyIndex(structs::list<body*>& bodies, body* body, const _size nbodies)
{
  if (body == NULL) {
    return cNPOS;
  }
  const _size wi = body->worldIndex;
  if (wi < nbodies && bodies[wi] == body) {
    return wi;
  }
  for (_size i = 0; i < nbodies; ++i) {
    if (bodies[i] == body) {
      body->worldIndex = i;
      return i;
    }
  }
  return cNPOS;
}

} // namespace

split_solver::split_solver(solver* asubsolv)
  : solver()
  , subsolver(asubsolv)
{
  nodes.resize(128);
}

split_solver::~split_solver()
{
  mSAFE_DELETE(subsolver);
}

_size
split_solver::solve(const float dt, physics::world* world)
{
  ASSERT(world != NULL);
  structs::list<body*>& bodies = world->bodies;
  _size Neq = equations.size();
  _size Nbodies = bodies.size();

  nodes.resize(Nbodies);

  for (_size i = 0; i < Nbodies; i++) {
    node_& node = nodes[i];
    node.body = bodies[i];
    node.children.clear();
    node.eqs.clear();
    node.visited = false;
  }

  for (_size k = 0; k < Neq; k++) {
    equation* eq = equations[k];
    if (eq == NULL || eq->bi == NULL || eq->bj == NULL) {
      continue;
    }
    const _size i = resolveBodyIndex(bodies, eq->bi, Nbodies);
    const _size j = resolveBodyIndex(bodies, eq->bj, Nbodies);
    if (i >= Nbodies || j >= Nbodies) {
      continue;
    }
    node_& ni = nodes[i];
    node_& nj = nodes[j];
    ni.children.push_back(&nj);
    ni.eqs.push_back(eq);
    nj.children.push_back(&ni);
    nj.eqs.push_back(eq);
  }

  node_* child = NULL;
  structs::binheap<equation*> eqs = structs::binheap<equation*>(
    structs::binheap<equation*>::ordering_type::TYPE_MIN);

  ASSERT(subsolver != NULL);
  subsolver->tolerance = tolerance;
  subsolver->iterations = iterations;

  _size maxIter = 0;
  _size islandCount = 0;
  while ((child = getUnvisitedNode(nodes))) {
    eqs.clear();
    islandBodies_.clear();
    bfs(child, islandBodies_, eqs);

    _size Neqs = eqs.size();
    for (_size i = 0; i < Neqs; i++) {
      subsolver->addEquation(eqs.flat_heap()[i]);
    }

    const _size islandIter = subsolver->solve(dt, world);
    if (islandIter > maxIter) {
      maxIter = islandIter;
    }
    subsolver->removeAllEquations();
    islandCount++;
  }

  world->stepStats.solverIslands = islandCount;
  return maxIter;
}

split_solver::node_*
split_solver::getUnvisitedNode(structs::list<split_solver::node_>& nodes_, const bool skipStatic)
{
  _size Nnodes = nodes_.size();
  for (_size i = 0; i < Nnodes; i++) {
    split_solver::node_& node_ = nodes_[i];
    if (node_.body == NULL) {
      continue;
    }
    if (!node_.visited && (!skipStatic || !(node_.body->type & body::STATIC))) {
      return &node_;
    }
  }
  return NULL;

}

split_solver::node_*
split_solver::getUnvisitedNode(structs::list<split_solver::node_*>& nodes_, const bool skipStatic)
{
  _size Nnodes = nodes_.size();
  for (_size i = 0; i < Nnodes; i++) {
    split_solver::node_* node_ = nodes_[i];
    ASSERT(node_ != NULL && node_->body != NULL);
    if (!node_->visited && (!skipStatic || !(node_->body->type & body::STATIC)))
      return node_;
  }
  return NULL;
}

void
visitFunc__(split_solver::node_* node,
            structs::list<body*>& bds,
            structs::binheap<equation*>& eqs)
{
  bds.push_back(node->body);
  _size Neqs = node->eqs.size();
  for (_size i = 0; i < Neqs; i++) {
    equation* eq = node->eqs[i];
    if (eqs.find(eq) == NULL) {
      eqs.insert(eq);
    }
  }
}

void
split_solver::bfs(split_solver::node_* root,
                 structs::list<body*>& bds,
                 structs::binheap<equation*>& eqs)
{
  structs::list<split_solver::node_*> queue;
  queue.push_back(root);
  root->visited = true;
  visitFunc__(root, bds, eqs);
  while (queue.size()) {
    split_solver::node_* node_ = queue.peek_back();
    queue.pop_back();
    split_solver::node_* child = NULL;
    while ((child = getUnvisitedNode(node_->children, false))) {
      child->visited = true;
      visitFunc__(child, bds, eqs);
      queue.push_back(child);
    }
  }
}

}
