#ifndef ENGINE_MATH_VEC2_H_
#define ENGINE_MATH_VEC2_H_

#include "./functions.h"

namespace math {

  class vec2 
  {
  public:
    float x, y;
    inline vec2(): x(0.0f), y(0.0f) {}
    inline vec2(float s) : x(s), y(s) {}
    inline vec2(float x, float y) : x(x), y(y) {}

    inline float& operator [] (int index) const { MATH_ASSERT(index >= 0 && index <= 1); return ((float*)this)[index]; }

    inline bool operator == (const vec2 &v) const { return x == v.x && y == v.y; }
    inline bool operator != (const vec2 &v) const { return !(*this == v); }
    inline bool operator == (float s)       const { return x == s && y == s; }
    inline bool operator != (float s)       const { return !(*this == s); }
    inline bool operator <  (const vec2 &v) const { return x < v.x && y < v.y; }
    inline bool operator >  (const vec2 &v) const { return x > v.x && y > v.y; }
    inline vec2 operator -  ()              const { return vec2(-x, -y); }

    inline vec2& operator += (const vec2 &v) { x += v.x; y += v.y; return *this; }
    inline vec2& operator -= (const vec2 &v) { x -= v.x; y -= v.y; return *this; }
    inline vec2& operator *= (const vec2 &v) { x *= v.x; y *= v.y; return *this; }
    inline vec2& operator /= (const vec2 &v) { x /= v.x; y /= v.y; return *this; }
    inline vec2& operator += (float s)       { x += s;   y += s;   return *this; }
    inline vec2& operator -= (float s)       { x -= s;   y -= s;   return *this; }
    inline vec2& operator *= (float s)       { x *= s;   y *= s;   return *this; }
    inline vec2& operator /= (float s)       { x /= s;   y /= s;   return *this; }

    inline vec2 operator + (const vec2 &v) const { return vec2(x + v.x, y + v.y); }
    inline vec2 operator - (const vec2 &v) const { return vec2(x - v.x, y - v.y); }
    inline vec2 operator * (const vec2 &v) const { return vec2(x * v.x, y * v.y); }
    inline vec2 operator / (const vec2 &v) const { return vec2(x / v.x, y / v.y); }
    inline vec2 operator + (float s)       const { return vec2(x + s,   y + s  ); }
    inline vec2 operator - (float s)       const { return vec2(x - s,   y - s  ); }
    inline vec2 operator * (float s)       const { return vec2(x * s,   y * s  ); }
    inline vec2 operator / (float s)       const { return vec2(x / s,   y / s  ); }

    inline float dot(const vec2 &v)   const { return x * v.x + y * v.y; }
    inline float cross(const vec2 &v) const { return x * v.y - y * v.x; }

    inline float length2() const { return dot(*this); }
    inline float length() const { return sqrtf(length2()); }
    inline vec2  abs() const { return vec2(fabs(x), fabs(y)); }
    inline vec2  normal() const { float s = length(); return s == 0.0 ? (*this) : (*this)*(1.0f/s); }  
    inline vec2& rotate(const vec2 &cs) { *this = vec2(x*cs.x - y*cs.y, x*cs.y + y*cs.x); return *this; }
    inline vec2& rotate(float angle) { vec2 cs; fast_sincos(angle, &cs.y, &cs.x); return rotate(cs); }
    //float angle()   const { return atan2f(y, x); }
  };

}

#endif
