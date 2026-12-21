#include "./components.h"

namespace data {

component::component(uint32 atype, game_object* cmpctx)
  : property_dictionary()
  , ctx(NULL)
  , type(atype)
{
  set_ctx(cmpctx);
}
component::~component() {}

void
component::set_ctx(game_object* newctx)
{
  ctx = newctx;
}

void
component::update(const float dt)
{}
void
component::paused_update()
{}

} // namespace data
