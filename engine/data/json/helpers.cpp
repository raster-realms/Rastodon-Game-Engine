#include "helpers.h"

namespace data { namespace json {

  bool parse_constr(
      data::json::object& obj, structs::string& type
    , data::json::array& args, data::json::object* constr_obj
  )
  {
    data::json::object& constr_= obj["*"].unwrap<data::json::object>();
    ASSERT(constr_.size() > 0); if(constr_.size() == 0) { return false; }
    if(constr_obj != NULL) { *constr_obj= constr_; }
    type= constr_["type"].unwrap<structs::string>();
    if(type.getLength() == 0) return false;
    args= constr_["args"].unwrap<data::json::array>();

    return true;
  }

} }

#include "./json_parse_impl.h"
#include "./json_convert_impl.h"