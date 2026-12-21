#include "./search_ctx.h"

#include "../math.h"

namespace graphs {

search_ctx::search_ctx()
  : visited(false)
  , closed(false)
  , f(0)
  , g(cINF)
  , h(0)
  , from(NULL)
  , node(NULL)
{
}

search_ctx::~search_ctx()
{
  if (node != NULL)
    node->unset_search_ctx();
}

}
