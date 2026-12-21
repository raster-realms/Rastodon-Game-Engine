#ifndef ENGINE_GRAPHS_SEARCHCTX_H_
#define ENGINE_GRAPHS_SEARCHCTX_H_

#include "./node.h"

namespace graphs {

// class node;
class search_ctx
{
public:
  search_ctx();
  virtual ~search_ctx();

  bool visited;
  bool closed;
  double f, g, h;
  graphs::search_ctx* from;
  graphs::node* node;
};
}
#endif