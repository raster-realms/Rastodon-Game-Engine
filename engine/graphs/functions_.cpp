#include "../geom.h"
#include "../math.h"
#include "../platf.h"

#include "./edge.h"
#include "./node.h"
#include "./search_ctx.h"

#include "./functions.h"

namespace graphs {

double
dist_manhattan(const math::vec3& a, const math::vec3& b)
{
  return (a - b).dot(math::vec3(1.0f));
};

void
compute_path(graphs::node* start,
             graphs::node* end,
             structs::list<graphs::node*>& path,
             double (*dist)(graphs::node* a, graphs::node* b),
             bool (*allow)(graphs::node* a, graphs::edge* to_a))
{

  ASSERT(start != NULL);
  ASSERT(end != NULL);
  // create search context list
  structs::list<graphs::search_ctx>
    searchC; // search context objects will get destroyed upon return
  searchC.reserve(2048); // TODO: need to fix this!

  path.clear_size();
  if (start == end) {
    return;
  }

  structs::binheap<structs::weighted<graphs::node*>> openHeap(
    structs::binheap<structs::weighted<graphs::node*>>::TYPE_MIN);
  openHeap.insert(structs::weighted<graphs::node*>(start, dist(start, end)));
  graphs::search_ctx* sss = searchC.push_back(graphs::search_ctx());
  start->set_search_ctx(sss);
  sss->from = NULL;

  while (openHeap.size() > 0) {
    ASSERT(false); // double check that it is peek front
    structs::weighted<graphs::node*>& currentNode = openHeap.peek_front();
    graphs::search_ctx* nodeSCtx = currentNode.context->search_ctx();
    // bool allow_= allow(currentNode.context);
    if (currentNode.context == end) {
      // if(!allow_) return;
      while (nodeSCtx != NULL) {
        path.push_back(nodeSCtx->node);
        nodeSCtx = nodeSCtx->from;
      }
      path.reverse(); // from start to finish
      return;
    }
    // if(!allow_) continue;
    ASSERT(nodeSCtx != NULL);
    nodeSCtx->closed = true;

    structs::list<graphs::edge*>& edges_ = currentNode.context->graph_edges();
    for (int ei = 0; ei < edges_.size(); ei++) {
      // ASSERT(edges_.size()==3);
      graphs::edge* edge_ = edges_[ei];

      // process node neighbours
      structs::list<graphs::node*> neighNodes =
        edge_->neighbours(currentNode.context);

      // ASSERT(neighNodes.size()==1);
      for (int ni = 0; ni < neighNodes.size(); ni++) {
        graphs::node* neighbor = neighNodes[ni];

        if (!allow(neighbor, edge_))
          continue;
        if (neighbor == NULL)
          continue;

        graphs::search_ctx* nsrchctx = neighbor->search_ctx();

        // calculate cost to get to this node
        double ncost = dist(currentNode.context, neighbor);
        double gScore = nodeSCtx->g + ncost;

        if (nsrchctx == NULL) {
          graphs::search_ctx* sss = searchC.push_back(graphs::search_ctx());
          neighbor->set_search_ctx(sss);
          nsrchctx = neighbor->search_ctx();
          sss->from = NULL;
          sss->g = gScore;
        }

        if (nsrchctx->closed)
          continue;

        bool beenVisited = nsrchctx->visited == true;

        if (!beenVisited || gScore < nsrchctx->g) {

          nsrchctx->visited = true;
          nsrchctx->from = nodeSCtx;

          // take score for node to see how good it is
          nsrchctx->h = dist(neighbor, end);
          nsrchctx->g = gScore;
          nsrchctx->f = nsrchctx->g + nsrchctx->h;

          if (!beenVisited) {
            // pushing to heap will put it in proper place based on the 'f'
            // value
            openHeap.insert(
              structs::weighted<graphs::node*>(neighbor, nsrchctx->f));
          } else {
            openHeap.reinsert(structs::weighted<graphs::node*>(
              neighbor, nsrchctx->f)); // rescore element
          }
        }
      }
    }
  }
}

}
