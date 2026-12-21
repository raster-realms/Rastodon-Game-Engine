#ifndef ENGINE_MATH_QUAT_H_
#define ENGINE_MATH_QUAT_H_

#include "./vec3.h"

namespace math{

  class basis;

  class quat
  {
  public:
    float x, y, z, w;

    inline vec3& xyz() const { return *((vec3*)&x); }

    inline quat(): x(0), y(0), z(0), w(1) {}
    inline quat(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}

    inline quat(const vec3 &axis, float angle) {
      float s, c;
      fast_sincos(angle * 0.5f, &s, &c);
      x = axis.x * s;
      y = axis.y * s;
      z = axis.z * s;
      w = c;
    }

    inline quat operator - () const { return quat(-x, -y, -z, -w); }
    inline quat operator + (const quat &q) const { return quat(x + q.x, y + q.y, z + q.z, w + q.w); }
    inline quat operator - (const quat &q) const { return quat(x - q.x, y - q.y, z - q.z, w - q.w); }

    inline quat operator * (const float s) const { return quat(x * s, y * s, z * s, w * s); }

    inline quat operator * (const quat &q) const {
      return quat(w * q.x + x * q.w + y * q.z - z * q.y,
                  w * q.y + y * q.w + z * q.x - x * q.z,
                  w * q.z + z * q.w + x * q.y - y * q.x,
                  w * q.w - x * q.x - y * q.y - z * q.z);
    }

    inline vec3 operator * (const vec3 &v) const {
      return v + xyz().cross(xyz().cross(v) + v * w) * 2.0f;
      //return (*this * quat(v.x, v.y, v.z, 0) * inverse().normal()).xyz();
    }

    inline bool operator == (const quat& b) const { return x == b.x && y == b.y && z == b.z && w == b.w; }
    inline bool operator != (const quat& oth) const { return !((*this) == oth); }

    inline float dot(const quat &q) const { return x * q.x + y * q.y + z * q.z + w * q.w; }
    inline float length2() const { return dot(*this); }
    inline float length() const { return sqrtf(length2()); }
    inline void normalize() { *this = normal(); }
    inline quat normal() const { return *this * (1.0f / length()); }

    inline quat conjugate() const { return quat(-x, -y, -z, w); }
    inline quat inverse() const { return conjugate() * (1.0f / length2()); }

    inline quat lerp(const quat &q, float t) const {
      if (t <= 0.0f) return *this;
      if (t >= 1.0f) return q;

      return dot(q) < 0 ? (*this - (q + *this) * t) : 
          (*this + (q - *this) * t);
    }
        
  };

  quat rot_xyz(const vec3 &angle);
  quat lerp_angle(const vec3 &a, const vec3 &b, float t);
  quat look_rot(const math::basis& basis);
  math::vec3 quat2_xyz(const math::quat& q);
}

#endif
