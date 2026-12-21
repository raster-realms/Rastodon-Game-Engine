#include "./object.h"
//#include "./structs.h"

namespace data {

namespace json {

template <>
bool parse<life_state>(data::json::value* val_, life_state* outp) {
  ASSERT(val_ != NULL && outp != NULL);
  if (val_->type() == data::json::value::TYPE_ARRAY) {
    data::json::array& arr_ = val_->unwrap<data::json::array>();
    outp->is_alive = arr_[0].unwrap<data::json::boolean>();
    outp->is_newly_created = arr_[1].unwrap<data::json::boolean>();
    outp->is_persistent = arr_[2].unwrap<data::json::boolean>();
    return true;
  }
  return false;
}
template <>
bool to_json<life_state>(life_state& val_, data::json::value* outp) {
  data::json::array valarr_;
  valarr_.push(val_.is_alive);
  valarr_.push(val_.is_newly_created);
  valarr_.push(val_.is_persistent);

  ASSERT(outp != NULL);
  *outp = valarr_;
  return true;
}

}  // namespace json
}  // namespace data