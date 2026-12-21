#include "./node.h"
#include "./search_ctx.h"

namespace graphs {

node::node()
  : m_searchctx(NULL)
{
  for (int chi = 0; chi < 4; chi++)
    character[chi] = 0.0f;
}

node::~node() {}

void
node::set_search_ctx(graphs::search_ctx* ctx)
{
  m_searchctx = ctx;
  m_searchctx->node = this;
}
void
node::unset_search_ctx()
{
  if (m_searchctx != NULL) {
    m_searchctx->node = NULL;
    m_searchctx = NULL;
  }
}

}