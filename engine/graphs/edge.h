#ifndef ENGINE_GRAPHS_EDGE_H_
#define ENGINE_GRAPHS_EDGE_H_

#include "../platf.h"
#include "./node.h"

namespace graphs {

class edge
{
public:
  edge() {}
  virtual ~edge() {}
  virtual const structs::list<graphs::node*> neighbours(
    graphs::node* from) const = 0;
};

}
#endif