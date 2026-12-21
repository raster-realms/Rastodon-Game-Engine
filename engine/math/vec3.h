#ifndef ENGINE_MATH_VEC3_H_
#define ENGINE_MATH_VEC3_H_

#include "./vec2.h"
#include "./functions.h"

namespace math {

  class basis;

  class vec3 
  {
  public:

    static inline float triple(const math::vec3& x, const math::vec3& y, const math::vec3& z) { return x.dot(y.cross(z)); }

    float x, y, z;

    inline vec3(): x(0.0f), y(0.0f), z(0.0f) {}
    inline vec3(float s): x(s), y(s), z(s) {}
    inline vec3(float x, float y, float z): x(x), y(y), z(z) {}
    inline vec3(const math::vec3& oth): x(oth.x), y(oth.y), z(oth.z) {}
    inline vec3(const vec2 &xy, float z = 0.0f): x(xy.x), y(xy.y), z(z) {}
    inline vec3(float lng, float lat): x(fast_sin(lat) * fast_cos(lng)), y(-fast_sin(lng)), z(fast_cos(lat) * fast_cos(lng)) {}

    inline vec2& xy() const { return *((vec2*)&x); }
    inline vec2& yz() const { return *((vec2*)&y); }

    inline float& operator [] (int index) const { MATH_ASSERT(index >= 0 && index <= 2); return ((float*)this)[index]; }

    inline bool operator == (const vec3 &v) const { return x == v.x && y == v.y && z == v.z; }
    inline bool operator != (const vec3 &v) const { return !(*this == v); }
    inline bool operator == (float s) const { return x == s && y == s && z == s; }
    inline bool operator != (float s) const { return !(*this == s); }
    inline bool operator < (const vec3 &v) const { return x < v.x && y < v.y && z < v.z; }
    inline bool operator > (const vec3 &v) const { return x > v.x && y > v.y && z > v.z; }
    inline vec3 operator - () const { return vec3(-x, -y, -z); }

    inline vec3& operator += (const vec3 &v) { x += v.x; y += v.y; z += v.z; return *this; }
    inline vec3& operator -= (const vec3 &v) { x -= v.x; y -= v.y; z -= v.z; return *this; }
    inline vec3& operator *= (const vec3 &v) { x *= v.x; y *= v.y; z *= v.z; return *this; }
    inline vec3& operator /= (const vec3 &v) { x /= v.x; y /= v.y; z /= v.z; return *this; }
    inline vec3& operator += (float s) { x += s;  y += s;  z += s;  return *this; }
    inline vec3& operator -= (float s) { x -= s;  y -= s;  z -= s;  return *this; }
    inline vec3& operator *= (float s) { x *= s;  y *= s;  z *= s;  return *this; }
    inline vec3& operator /= (float s) { x /= s;  y /= s;  z /= s;  return *this; }

    inline vec3 operator + (const vec3 &v) const { return vec3(x + v.x, y + v.y, z + v.z); }
    inline vec3 operator - (const vec3 &v) const { return vec3(x - v.x, y - v.y, z - v.z); }
    inline vec3 operator * (const vec3 &v) const { return vec3(x * v.x, y * v.y, z * v.z); }
    inline vec3 operator / (const vec3 &v) const { return vec3(x / v.x, y / v.y, z / v.z); }
    inline vec3 operator + (float s) const { return vec3(x + s,  y + s,  z + s);  }
    inline vec3 operator - (float s) const { return vec3(x - s,  y - s,  z - s);  }
    inline vec3 operator * (float s) const { return vec3(x * s,  y * s,  z * s);  }
    inline vec3 operator / (float s) const { return vec3(x / s,  y / s,  z / s);  }

    vec3 operator * (const basis &bas) const;
    vec3 operator / (const basis &bas) const;

    inline float comp (const math::vec3& to) const { return dot(to)/to.length(); }
    inline vec3 project (const math::vec3& to) const { return to*dot(to)/to.length2(); }

    inline vec3 inverse() const { return vec3(1.0f/x, 1.0f/y, 1.0f/z);  }

    inline float dot(const vec3 &v)  const { return x * v.x + y * v.y + z * v.z; }
    inline vec3 cross(const vec3 &v) const { return vec3(y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x); }

    inline float length2() const { return dot(*this); }
    inline float length() const { return sqrtf(length2()); }
    inline vec3 abs()   const { return vec3(fabs(x), fabs(y), fabs(z)); }
    inline vec3 normal() const { if(math::fabs(length2()- 1.0f)< cEPS_E5) return (*this); float s = length(); return s == 0.0f ? (*this) : (*this)*(1.0f/s); }
    inline vec3 axisXZ() const { return (fabs(x) > fabs(z)) ? vec3(float(sign(x)), 0, 0) : vec3(0, 0, float(sign(z))); }
    inline vec3 reflect(const vec3 &n) const { return *this - n * (dot(n) * 2.0f); }

    inline vec3 lerp(const vec3 &v, const float t) const
    {
      if (t <= 0.0) return *this;
      if (t >= 1.0) return v;
      return *this + (v - *this) * t; 
    }

    inline vec3 rotateY(float angle) const { float s, c; fast_sincos(angle, &s, &c); return vec3(x*c - z*s, y, x*s + z*c); }
    inline float angle(const vec3 &v) const { return dot(v) / (length() * v.length()); }

    //float angleY() const { return atan2f(z, x); }
  };

  void vec2_basis(const math::vec3 norm, math::vec3& t1, math::vec3& t2);
}

#endif
