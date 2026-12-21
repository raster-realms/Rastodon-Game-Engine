#ifndef ENGINE_DATA_OBJECTS_PROPERTIES_MAP_H_
#define ENGINE_DATA_OBJECTS_PROPERTIES_MAP_H_

#include "./components.h"

namespace data {

class properties_map : public component {
 public:
  properties_map();
  properties_map(const properties_map& oth);
  virtual ~properties_map();

  mCLONEABLE(data::properties_map);

  virtual void to_json(data::json::object* changes_obj);
  virtual void from_json(data::json::object* changes_obj);

  structs::hashmap<structs::string, data::json::value> values;
};

}  // namespace data

#endif
