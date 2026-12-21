#include "./controller.h"

namespace scene {

controller::controller(const structs::string& className)
  : data::component((uint32)data::component_type::COMP_CONTROLLER)
  , class_name(className)
{
}

controller::controller(const ::scene::controller& oth)
  : data::component((uint32)data::component_type::COMP_CONTROLLER)
{
}

}