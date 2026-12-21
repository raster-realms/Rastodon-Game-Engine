#include "./properties_map.h"

#include "../json/jsmnpp.h"

namespace data {

properties_map::properties_map()
  : component((uint32)component_type::COMP_PROPS_LIST)
{
}

properties_map::properties_map(const properties_map& oth)
  : component((uint32)component_type::COMP_PROPS_LIST)
  , values(oth.values)
{
}

properties_map::~properties_map() {}

void
properties_map::to_json(data::json::object* changes_obj)
{
  for (int ki = 0; ki < values.size(); ++ki) {
    const structs::pair<structs::string&, data::json::value&> kv =
        values.keyval(ki);
    (*changes_obj)[kv.first] = kv.second;
  }
}

void
properties_map::from_json(data::json::object* changes_obj)
{
  values.clear();
  for (int pi = 0; pi < changes_obj->size(); ++pi) {
    const structs::string& key = changes_obj->map().keys()[pi];
    values.set(key, (*changes_obj)[key]);
  }
}

}  // namespace data
