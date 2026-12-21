#ifndef ENGINE_GRAPHS_NODE_H_
#define ENGINE_GRAPHS_NODE_H_

#include "../platf.h"

namespace graphs {

class edge;
class search_ctx;
class node
{
public:
  node();
  virtual ~node();
  virtual structs::list<graphs::edge*>& graph_edges() = 0;

  float character[4];

  void set_search_ctx(graphs::search_ctx* ctx);
  void unset_search_ctx();
  inline graphs::search_ctx* search_ctx() const { return m_searchctx; }

protected:
  graphs::search_ctx* m_searchctx;
};

}
#endif