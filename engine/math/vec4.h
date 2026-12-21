#ifndef ENGINE_MATH_VEC4_H_
#define ENGINE_MATH_VEC4_H_

#include "./quat.h"
#include "./vec3.h"

namespace math {

class vec4
{
public:
  float x, y, z, w;

  inline vec3& xyz() const { return *((vec3*)&x); }
  inline vec2& xy() const { return *((vec2*)&x); }
  inline vec2& yz() const { return *((vec2*)&y); }
  inline vec2& zw() const { return *((vec2*)&z); }

  inline float dot(const vec4& v) const
  {
    return x * v.x + y * v.y + z * v.z + w * v.w;
  }
  inline float length2() const { return dot(*this); }

  inline vec4()
    : x(0.0f)
    , y(0.0f)
    , z(0.0f)
    , w(0.0f)
  {
  }
  inline vec4(float s)
    : x(s)
    , y(s)
    , z(s)
    , w(s)
  {
  }
  inline vec4(float x, float y, float z, float w)
    : x(x)
    , y(y)
    , z(z)
    , w(w)
  {
  }
  inline vec4(const vec3& xyz)
    : x(xyz.x)
    , y(xyz.y)
    , z(xyz.z)
    , w(0)
  {
  }
  inline vec4(const vec3& xyz, float w)
    : x(xyz.x)
    , y(xyz.y)
    , z(xyz.z)
    , w(w)
  {
  }
  inline vec4(const vec2& xy, const vec2& zw)
    : x(xy.x)
    , y(xy.y)
    , z(zw.x)
    , w(zw.y)
  {
  }
  inline vec4(const quat& quat)
    : x(quat.x)
    , y(quat.y)
    , z(quat.z)
    , w(quat.w)
  {
  }

  inline float& operator[](int index) const
  {
    MATH_ASSERT(index >= 0 && index <= 3);
    return ((float*)this)[index];
  }

  inline bool operator==(const vec4& v) const
  {
    return x == v.x && y == v.y && z == v.z && w == v.w;
  }
  inline bool operator!=(const vec4& v) const { return !(*this == v); }

  inline vec4 operator+(const vec4& v) const
  {
    return vec4(x + v.x, y + v.y, z + v.z, w + v.w);
  }
  inline vec4 operator-(const vec4& v) const
  {
    return vec4(x - v.x, y - v.y, z - v.z, w - v.w);
  }
  inline vec4 operator*(const vec4& v) const
  {
    return vec4(x * v.x, y * v.y, z * v.z, w * v.w);
  }
  inline vec4& operator*=(const vec4& v)
  {
    x *= v.x;
    y *= v.y;
    z *= v.z;
    w *= v.w;
    return *this;
  }

  inline vec4 lerp(const vec4& v, const float t) const
  {
    if (t <= 0.0f)
      return *this;
    if (t >= 1.0f)
      return v;
    return *this + (v - *this) * t;
  }
};

}

#endif
