#ifndef ENGINE_DATA_OBJECTS_COMPONENT_H_
#define ENGINE_DATA_OBJECTS_COMPONENT_H_


#include "./object.h"

namespace data {

class component : public property_dictionary
{
public:
  friend class game_object;
  component(uint32 type = (uint32)component_type::COMP_GENERIC,
            game_object* cmpctx = NULL);
  virtual ~component();

  game_object* ctx;

  virtual void set_ctx(game_object* newctx);

  virtual void init() {}

  virtual void update(const float dt);
  virtual void paused_update();

protected:
  uint32 type;
};

} // namespace data
#endif