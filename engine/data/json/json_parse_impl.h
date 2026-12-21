#include "../property.h"
#include "helpers.h"

namespace data {
namespace json {

// JSON parsers

// primitives
template<>
bool
parse<bool>(data::json::value* val_, bool* outp)
{
  ASSERT(val_ != NULL && outp != NULL);
  if (val_->type() == data::json::value::TYPE_BOOLEAN) {
    *outp = val_->unwrap<data::json::boolean>();
    return true;
  }
  return false;
}
template<>
bool
parse<uint64>(data::json::value* val_, uint64* outp)
{
  ASSERT(val_ != NULL && outp != NULL);
  if (val_->type() == data::json::value::TYPE_NUMBER) {
    double dbl_ = val_->unwrap<data::json::number>();
    *outp = math::floor(dbl_);
    return true;
  }
  return false;
}
template<>
bool
parse<int64>(data::json::value* val_, int64* outp)
{
  ASSERT(val_ != NULL && outp != NULL);
  if (val_->type() == data::json::value::TYPE_NUMBER) {
    double dbl_ = val_->unwrap<data::json::number>();
    *outp = math::floor(dbl_);
    return true;
  }
  return false;
}
template<>
bool
parse<double>(data::json::value* val_, double* outp)
{
  ASSERT(val_ != NULL && outp != NULL);
  if (val_->type() == data::json::value::TYPE_NUMBER) {
    *outp = val_->unwrap<data::json::number>();
    return true;
  }
  return false;
}
template<>
bool
parse<structs::string>(data::json::value* val_, structs::string* outp)
{
  ASSERT(val_ != NULL && outp != NULL);
  if (val_->type() == data::json::value::TYPE_STRING) {
    *outp = val_->unwrap<data::json::string>();
    return true;
  }
  return false;
}

// math
template<>
bool
parse<math::vec2>(data::json::value* val_, math::vec2* outp)
{
  ASSERT(val_ != NULL && outp != NULL);
  if (val_->type() == data::json::value::TYPE_ARRAY) {
    data::json::array& nodposarr = val_->unwrap<data::json::array>();
    if (nodposarr.size() == 2) {
      outp->x = nodposarr[0].unwrap<double>();
      outp->y = nodposarr[1].unwrap<double>();
      return true;
    }
  }
  return false;
}
template<>
bool
parse<math::vec3>(data::json::value* val_, math::vec3* outp)
{
  ASSERT(val_ != NULL && outp != NULL);
  if (val_->type() == data::json::value::TYPE_ARRAY) {
    data::json::array& nodposarr = val_->unwrap<data::json::array>();
    if (nodposarr.size() == 3) {
      outp->x = nodposarr[0].unwrap<double>();
      outp->y = nodposarr[1].unwrap<double>();
      outp->z = nodposarr[2].unwrap<double>();
      return true;
    }
  }
  return false;
}
template<>
bool
parse<math::vec4>(data::json::value* val_, math::vec4* outp)
{
  ASSERT(val_ != NULL && outp != NULL);
  if (val_->type() == data::json::value::TYPE_ARRAY) {
    data::json::array& nodposarr = val_->unwrap<data::json::array>();
    if (nodposarr.size() == 4) {
      outp->x = nodposarr[0].unwrap<double>();
      outp->y = nodposarr[1].unwrap<double>();
      outp->z = nodposarr[2].unwrap<double>();
      outp->w = nodposarr[3].unwrap<double>();
      return true;
    }
  }
  return false;
}
template<>
bool
parse<math::quat>(data::json::value* val_, math::quat* outp)
{
  ASSERT(val_ != NULL && outp != NULL);
  if (val_->type() == data::json::value::TYPE_ARRAY) {
    data::json::array& nodposarr = val_->unwrap<data::json::array>();
    if (nodposarr.size() == 4) // quat
    {
      outp->x = nodposarr[0].unwrap<double>();
      outp->y = nodposarr[1].unwrap<double>();
      outp->z = nodposarr[2].unwrap<double>();
      outp->w = nodposarr[3].unwrap<double>();
      return true;
    } else if (nodposarr.size() == 3) // oiler angles
    {
      math::vec3 oilerAngles;
      oilerAngles.x = nodposarr[0].unwrap<double>();
      oilerAngles.y = nodposarr[1].unwrap<double>();
      oilerAngles.z = nodposarr[2].unwrap<double>();
      *outp = math::rot_xyz(oilerAngles * cDEG2RAD);
      return true;
    }
  }
  return false;
}
template<>
bool
parse<math::mat3>(data::json::value* val_, math::mat3* outp)
{
  ASSERT(val_ != NULL && outp != NULL);
  if (val_->type() == data::json::value::TYPE_ARRAY) {
    data::json::array& nodposarr = val_->unwrap<data::json::array>();
    if (nodposarr.size() == 9) {
      // first col
      outp->e00 = nodposarr[0].unwrap<double>();
      outp->e10 = nodposarr[1].unwrap<double>();
      outp->e20 = nodposarr[2].unwrap<double>();
      // sec col
      outp->e01 = nodposarr[3].unwrap<double>();
      outp->e11 = nodposarr[4].unwrap<double>();
      outp->e21 = nodposarr[5].unwrap<double>();
      // third col
      outp->e02 = nodposarr[6].unwrap<double>();
      outp->e12 = nodposarr[7].unwrap<double>();
      outp->e22 = nodposarr[8].unwrap<double>();

      return true;
    }
  }
  return false;
}
template<>
bool
parse<math::mat4>(data::json::value* val_, math::mat4* outp)
{
  ASSERT(val_ != NULL && outp != NULL);
  if (val_->type() == data::json::value::TYPE_ARRAY) {
    data::json::array& nodposarr = val_->unwrap<data::json::array>();
    if (nodposarr.size() == 16) {
      // first col
      outp->e00 = nodposarr[0].unwrap<double>();
      outp->e10 = nodposarr[1].unwrap<double>();
      outp->e20 = nodposarr[2].unwrap<double>();
      outp->e30 = nodposarr[3].unwrap<double>();
      // sec col
      outp->e01 = nodposarr[4].unwrap<double>();
      outp->e11 = nodposarr[5].unwrap<double>();
      outp->e21 = nodposarr[6].unwrap<double>();
      outp->e31 = nodposarr[7].unwrap<double>();
      // third col
      outp->e02 = nodposarr[8].unwrap<double>();
      outp->e12 = nodposarr[9].unwrap<double>();
      outp->e22 = nodposarr[10].unwrap<double>();
      outp->e32 = nodposarr[11].unwrap<double>();
      // forth col
      outp->e03 = nodposarr[12].unwrap<double>();
      outp->e13 = nodposarr[13].unwrap<double>();
      outp->e23 = nodposarr[14].unwrap<double>();
      outp->e33 = nodposarr[15].unwrap<double>();

      return true;
    }
  }
  return false;
}

} // namespace json
} // namespace data