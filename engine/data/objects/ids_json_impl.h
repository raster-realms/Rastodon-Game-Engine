
#include "./structs.h"
#include "./objects_graph.h"

namespace data {
namespace json {

template<>
bool
parse<data::g_id>(data::json::value* val, g_id* outp)
{
  ASSERT(val != NULL && outp != NULL);
  if (val->type() == data::json::value::TYPE_ARRAY) {
    data::json::array& arr_ = val->unwrap<data::json::array>();
    data::json::number first_ = arr_[0].unwrap<data::json::number>();
    outp->i = (first_ < 0) ? cNPOS : (_size)first_;

    data::json::number second_ = arr_[1].unwrap<data::json::number>();
    ASSERT((data::g_type)second_ < data::g_type::GTYPE_COUNT);
    outp->gtype= (data::g_type)second_;

    structs::string& collname = arr_[2].unwrap<structs::string>();
    objects_graph** coll_ = objects_graph::global_graphs[collname];
    if (coll_ != NULL) {
      outp->graph = *coll_;
    } else {
      outp->graph = NULL;
    }
    return true;
  }
  return false;
}

template<>
bool
to_json<data::g_id>(g_id& val, data::json::value* outp)
{
  data::json::array valarr_;
  if (val.i == cNPOS) {
    valarr_.push(data::json::number(-1));
  } else {
    valarr_.push(data::json::number(val.i));
  }

  valarr_.push(data::json::number(val.gtype));

  if (val.graph != NULL) {
    valarr_.push(data::json::string(val.graph->get_id()));
  } else {
    valarr_.push(data::json::string("null"));
  }

  ASSERT(outp != NULL);
  *outp = valarr_;
  return true;
}

template<>
bool
parse<data::g_object_id>(data::json::value* val, g_object_id* outp)
{
  bool res= parse<data::g_id>(val, outp);
  ASSERT(!res || outp->gtype == data::g_type::GTYPE_OBJECT);
  return res;
}

template<>
bool
to_json<data::g_object_id>(g_object_id& val, data::json::value* outp)
{
  return to_json<data::g_id>(val, outp);
}

} // namespace json

}