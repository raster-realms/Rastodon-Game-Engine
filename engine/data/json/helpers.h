#ifndef ENGINE_DATA_JSON_HELPERS_H_
#define ENGINE_DATA_JSON_HELPERS_H_

#include "./jsmnpp.h"

#include "../../platf.h"
#include "../../ui.h"

namespace data { namespace json {

  bool parse_constr(
      data::json::object& obj, structs::string& type
    , data::json::array& args, data::json::object* constr_obj= NULL
  );

  inline bool type_eq(const structs::string& type, const char* name)
  {
    return type.equals_i(name);
  }

  template <typename T> bool parse(data::json::value* val_, T* outp);
  template <typename T> bool to_json(T& val_, data::json::value* outp);

} }

#endif