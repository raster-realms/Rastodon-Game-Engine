#include "../property.h"
#include "helpers.h"

namespace data {
namespace json {

// JSON serialisers

#define TO_JSON_PRIMITIV_TMPL_(val_, outp_, type_)                             \
  ASSERT(outp != NULL);                                                        \
  *outp_ = data::json::value(val_);                                            \
  return (outp_->type() == type_);

// primitives
template<>
bool
to_json<bool>(bool& val_, data::json::value* outp)
{
  TO_JSON_PRIMITIV_TMPL_(val_, outp, data::json::value::TYPE_BOOLEAN);
}
template<>
bool
to_json<uint64>(uint64& val_, data::json::value* outp)
{
  TO_JSON_PRIMITIV_TMPL_((double)val_, outp, data::json::value::TYPE_NUMBER);
}
template<>
bool
to_json<int64>(int64& val_, data::json::value* outp)
{
  TO_JSON_PRIMITIV_TMPL_((double)val_, outp, data::json::value::TYPE_NUMBER);
}
template<>
bool
to_json<double>(double& val_, data::json::value* outp)
{
  TO_JSON_PRIMITIV_TMPL_(val_, outp, data::json::value::TYPE_NUMBER);
}
template<>
bool
to_json<structs::string>(structs::string& val_, data::json::value* outp)
{
  TO_JSON_PRIMITIV_TMPL_(val_, outp, data::json::value::TYPE_STRING);
}

#undef TO_JSON_PRIMITIV_TMPL_

// math
template<>
bool
to_json<math::vec2>(math::vec2& val_, data::json::value* outp)
{
  data::json::array valarr_;
  valarr_.push(val_.x);
  valarr_.push(val_.y);

  ASSERT(outp != NULL);
  *outp = valarr_;
  return true;
}
template<>
bool
to_json<math::vec3>(math::vec3& val_, data::json::value* outp)
{
  data::json::array valarr_;
  valarr_.push(val_.x);
  valarr_.push(val_.y);
  valarr_.push(val_.z);

  ASSERT(outp != NULL);
  *outp = valarr_;
  return true;
}
template<>
bool
to_json<math::vec4>(math::vec4& val_, data::json::value* outp)
{
  data::json::array valarr_;
  valarr_.push(val_.x);
  valarr_.push(val_.y);
  valarr_.push(val_.z);
  valarr_.push(val_.w);

  ASSERT(outp != NULL);
  *outp = valarr_;
  return true;
}
template<>
bool
to_json<math::quat>(math::quat& val_, data::json::value* outp)
{
  data::json::array valarr_;
  valarr_.push(val_.x);
  valarr_.push(val_.y);
  valarr_.push(val_.z);
  valarr_.push(val_.w);

  ASSERT(outp != NULL);
  *outp = valarr_;
  return true;
}
template<>
bool
to_json<math::mat3>(math::mat3& val_, data::json::value* outp)
{
  data::json::array valarr_;
  // first col
  valarr_.push(val_.e00);
  valarr_.push(val_.e10);
  valarr_.push(val_.e20);
  // second col
  valarr_.push(val_.e01);
  valarr_.push(val_.e11);
  valarr_.push(val_.e21);
  // third col
  valarr_.push(val_.e02);
  valarr_.push(val_.e12);
  valarr_.push(val_.e22);

  ASSERT(outp != NULL);
  *outp = valarr_;
  return true;
}
template<>
bool
to_json<math::mat4>(math::mat4& val_, data::json::value* outp)
{
  data::json::array valarr_;
  // first col
  valarr_.push(val_.e00);
  valarr_.push(val_.e10);
  valarr_.push(val_.e20);
  valarr_.push(val_.e30);
  // second col
  valarr_.push(val_.e01);
  valarr_.push(val_.e11);
  valarr_.push(val_.e21);
  valarr_.push(val_.e31);
  // third col
  valarr_.push(val_.e02);
  valarr_.push(val_.e12);
  valarr_.push(val_.e22);
  valarr_.push(val_.e32);
  // fourth col
  valarr_.push(val_.e03);
  valarr_.push(val_.e13);
  valarr_.push(val_.e23);
  valarr_.push(val_.e33);

  ASSERT(outp != NULL);
  *outp = valarr_;
  return true;
}

}
}