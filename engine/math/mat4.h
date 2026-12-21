#ifndef ENGINE_MATH_MAT4_H_
#define ENGINE_MATH_MAT4_H_

#include "./functions.h"
#include "./mat3.h"
#include "./quat.h"
#include "./vec3.h"
#include "./vec4.h"

#include <string.h>


namespace math {

class mat4 {
 public:
  float e00, e10, e20, e30, e01, e11, e21, e31, e02, e12, e22, e32, e03, e13,
      e23, e33;

  inline vec4 &right() const { return *((vec4 *)&e00); }
  inline vec4 &up() const { return *((vec4 *)&e01); }
  inline vec4 &dir() const { return *((vec4 *)&e02); }
  inline vec4 &offset() const { return *((vec4 *)&e03); }

  inline mat4() { identity(); }

  inline mat4(float diagonal) {
    identity();
    e00 = e11 = e22 = e33 = diagonal;
  }

  inline mat4(float e00, float e10, float e20, float e30, float e01, float e11,
              float e21, float e31, float e02, float e12, float e22, float e32,
              float e03, float e13, float e23, float e33)
      : e00(e00),
        e10(e10),
        e20(e20),
        e30(e30),
        e01(e01),
        e11(e11),
        e21(e21),
        e31(e31),
        e02(e02),
        e12(e12),
        e22(e22),
        e32(e32),
        e03(e03),
        e13(e13),
        e23(e23),
        e33(e33) {}

  inline mat4(const math::mat3 &oth)
      : e00(oth.e00),
        e10(oth.e10),
        e20(oth.e20),
        e30(0.0),
        e01(oth.e01),
        e11(oth.e11),
        e21(oth.e21),
        e31(0.0),
        e02(oth.e02),
        e12(oth.e12),
        e22(oth.e22),
        e32(0.0),
        e03(0.0),
        e13(0.0),
        e23(0.0),
        e33(0.0) {}

  inline mat4(float mat[16])
      : e00(mat[0]),
        e10(mat[1]),
        e20(mat[2]),
        e30(mat[3]),
        e01(mat[4]),
        e11(mat[5]),
        e21(mat[6]),
        e31(mat[7]),
        e02(mat[8]),
        e12(mat[9]),
        e22(mat[10]),
        e32(mat[11]),
        e03(mat[12]),
        e13(mat[13]),
        e23(mat[14]),
        e33(mat[15]) {}

  inline mat4(const quat &rot, const vec3 &pos) {
    setRot(rot);
    setPos(pos);
    e30 = e31 = e32 = 0.0f;
    e33 = 1.0f;
  }

  // ORTHOGRAPHIC PROJECTION TRANSFORM
  inline mat4(float l, float r, float b, float t, float znear, float zfar) {
    identity();
    e00 = 2.0f / (r - l);
    e11 = 2.0f / (t - b);
    e22 = 2.0f / (znear - zfar);
    e03 = (l + r) / (l - r);
    e13 = (b + t) / (b - t);
    e23 = (zfar + znear) / (znear - zfar);
  }

  // PERSPECTIVE PROJECTION TRANSFORM
  inline mat4(float fov, float aspect, float znear, float zfar) {
    float k = 1.0f / fast_tan(fov * 0.5f * cDEG2RAD);
    identity();
    if (aspect >= 1.0f) {
      e00 = k / aspect;
      e11 = k;
    } else {
      e00 = k;
      e11 = k * aspect;
    }
    e22 = (znear + zfar) / (znear - zfar);
    e33 = 0.0f;
    e32 = -1.0f;
    e23 = 2.0f * zfar * znear / (znear - zfar);
  }

  // VIEW TRANSFORM
  inline mat4(const vec3 &from, const vec3 &at, const vec3 &up) {
    vec3 r, u, d;
    d = (from - at).normal();
    r = up.cross(d).normal();
    u = d.cross(r);

    this->right() = vec4(r, 0.0f);
    this->up() = vec4(u, 0.0f);
    this->dir() = vec4(d, 0.0f);
    this->offset() = vec4(from, 1.0f);
  }

  inline mat4(const vec4 &reflectPlane) {
    float a = reflectPlane.x, b = reflectPlane.y, c = reflectPlane.z,
          d = reflectPlane.w;

    right() = vec4(1 - 2 * a * a, -2 * b * a, -2 * c * a, 0);
    up() = vec4(-2 * a * b, 1 - 2 * b * b, -2 * c * b, 0);
    dir() = vec4(-2 * a * c, -2 * b * c, 1 - 2 * c * c, 0);
    offset() = vec4(-2 * a * d, -2 * b * d, -2 * c * d, 1);
  }

  inline void identity() {
    ::memset(&(this->e00), 0, sizeof(float) * 16);
    // e10 = e20 = e30 = e01 = e21 = e31 = e02 = e12 = e32 = e03 = e13 = e23 =
    // 0.0f;
    e00 = e11 = e22 = e33 = 1.0f;
  }

  inline mat4 operator*(const mat4 &m) const {
    mat4 r;
    r.e00 = e00 * m.e00 + e01 * m.e10 + e02 * m.e20 + e03 * m.e30;
    r.e10 = e10 * m.e00 + e11 * m.e10 + e12 * m.e20 + e13 * m.e30;
    r.e20 = e20 * m.e00 + e21 * m.e10 + e22 * m.e20 + e23 * m.e30;
    r.e30 = e30 * m.e00 + e31 * m.e10 + e32 * m.e20 + e33 * m.e30;
    r.e01 = e00 * m.e01 + e01 * m.e11 + e02 * m.e21 + e03 * m.e31;
    r.e11 = e10 * m.e01 + e11 * m.e11 + e12 * m.e21 + e13 * m.e31;
    r.e21 = e20 * m.e01 + e21 * m.e11 + e22 * m.e21 + e23 * m.e31;
    r.e31 = e30 * m.e01 + e31 * m.e11 + e32 * m.e21 + e33 * m.e31;
    r.e02 = e00 * m.e02 + e01 * m.e12 + e02 * m.e22 + e03 * m.e32;
    r.e12 = e10 * m.e02 + e11 * m.e12 + e12 * m.e22 + e13 * m.e32;
    r.e22 = e20 * m.e02 + e21 * m.e12 + e22 * m.e22 + e23 * m.e32;
    r.e32 = e30 * m.e02 + e31 * m.e12 + e32 * m.e22 + e33 * m.e32;
    r.e03 = e00 * m.e03 + e01 * m.e13 + e02 * m.e23 + e03 * m.e33;
    r.e13 = e10 * m.e03 + e11 * m.e13 + e12 * m.e23 + e13 * m.e33;
    r.e23 = e20 * m.e03 + e21 * m.e13 + e22 * m.e23 + e23 * m.e33;
    r.e33 = e30 * m.e03 + e31 * m.e13 + e32 * m.e23 + e33 * m.e33;
    return r;
  }

  inline mat4 operator*(const float &s) const {
    mat4 r;
    r.e00 = e00 * s;
    r.e10 = e10 * s;
    r.e20 = e20 * s;
    r.e30 = e30 * s;
    r.e01 = e01 * s;
    r.e11 = e11 * s;
    r.e21 = e21 * s;
    r.e31 = e31 * s;
    r.e02 = e02 * s;
    r.e12 = e12 * s;
    r.e22 = e22 * s;
    r.e32 = e32 * s;
    r.e03 = e03 * s;
    r.e13 = e13 * s;
    r.e23 = e23 * s;
    r.e33 = e33 * s;
    return r;
  }

  inline mat4 operator+(const mat4 &oth) const {
    mat4 r;
    r.e00 = e00 + oth.e00;
    r.e10 = e10 + oth.e10;
    r.e20 = e20 + oth.e20;
    r.e30 = e30 + oth.e30;
    r.e01 = e01 + oth.e01;
    r.e11 = e11 + oth.e11;
    r.e21 = e21 * oth.e21;
    r.e31 = e31 * oth.e31;
    r.e02 = e02 * oth.e02;
    r.e12 = e12 * oth.e12;
    r.e22 = e22 * oth.e22;
    r.e32 = e32 * oth.e32;
    r.e03 = e03 * oth.e03;
    r.e13 = e13 * oth.e13;
    r.e23 = e23 * oth.e23;
    r.e33 = e33 * oth.e33;
    return r;
  }

  inline bool operator==(const mat4 &oth) const {
    return right() == oth.right() && dir() == oth.dir() && up() == oth.up() &&
           offset() == oth.offset();
  }

  inline bool operator!=(const mat4 &oth) const { return !((*this) == oth); }

  inline vec3 operator*(const vec3 &v) const {
    return vec3(e00 * v.x + e01 * v.y + e02 * v.z + e03,
                e10 * v.x + e11 * v.y + e12 * v.z + e13,
                e20 * v.x + e21 * v.y + e22 * v.z + e23);
  }

  inline vec4 operator*(const vec4 &v) const {
    return vec4(e00 * v.x + e01 * v.y + e02 * v.z + e03 * v.w,
                e10 * v.x + e11 * v.y + e12 * v.z + e13 * v.w,
                e20 * v.x + e21 * v.y + e22 * v.z + e23 * v.w,
                e30 * v.x + e31 * v.y + e32 * v.z + e33 * v.w);
  }

  inline void translate(const vec3 &offset) {
    mat4 m;
    m.identity();
    m.setPos(offset);
    *this = *this * m;
  };

  inline void scale(const vec3 &factor) {
    mat4 m;
    m.identity();
    m.e00 = factor.x;
    m.e11 = factor.y;
    m.e22 = factor.z;
    *this = *this * m;
  }

  inline void rotateX(float angle) {
    mat4 m;
    m.identity();
    float s, c;
    fast_sincos(angle, &s, &c);
    m.e11 = c;
    m.e21 = s;
    m.e12 = -s;
    m.e22 = c;
    *this = *this * m;
  }

  inline void rotateY(float angle) {
    mat4 m;
    m.identity();
    float s, c;
    fast_sincos(angle, &s, &c);
    m.e00 = c;
    m.e20 = -s;
    m.e02 = s;
    m.e22 = c;
    *this = *this * m;
  }

  inline void rotateZ(float angle) {
    mat4 m;
    m.identity();
    float s, c;
    fast_sincos(angle, &s, &c);
    m.e00 = c;
    m.e01 = -s;
    m.e10 = s;
    m.e11 = c;
    *this = *this * m;
  }

  inline void rotateYXZ(const vec3 &angle) {
    float s, c, a, b;

    if (angle.y != 0.0f) {
      fast_sincos(angle.y, &s, &c);

      a = e00 * c - e02 * s;
      b = e02 * c + e00 * s;
      e00 = a;
      e02 = b;

      a = e10 * c - e12 * s;
      b = e12 * c + e10 * s;
      e10 = a;
      e12 = b;

      a = e20 * c - e22 * s;
      b = e22 * c + e20 * s;
      e20 = a;
      e22 = b;
    }

    if (angle.x != 0.0f) {
      fast_sincos(angle.x, &s, &c);

      a = e01 * c + e02 * s;
      b = e02 * c - e01 * s;
      e01 = a;
      e02 = b;

      a = e11 * c + e12 * s;
      b = e12 * c - e11 * s;
      e11 = a;
      e12 = b;

      a = e21 * c + e22 * s;
      b = e22 * c - e21 * s;
      e21 = a;
      e22 = b;
    }

    if (angle.z != 0.0f) {
      fast_sincos(angle.z, &s, &c);

      a = e00 * c + e01 * s;
      b = e01 * c - e00 * s;
      e00 = a;
      e01 = b;

      a = e10 * c + e11 * s;
      b = e11 * c - e10 * s;
      e10 = a;
      e11 = b;

      a = e20 * c + e21 * s;
      b = e21 * c - e20 * s;
      e20 = a;
      e21 = b;
    }
  }

  inline void lerp(const mat4 &m, float t) {
    e00 += (m.e00 - e00) * t;
    e01 += (m.e01 - e01) * t;
    e02 += (m.e02 - e02) * t;
    e03 += (m.e03 - e03) * t;

    e10 += (m.e10 - e10) * t;
    e11 += (m.e11 - e11) * t;
    e12 += (m.e12 - e12) * t;
    e13 += (m.e13 - e13) * t;

    e20 += (m.e20 - e20) * t;
    e21 += (m.e21 - e21) * t;
    e22 += (m.e22 - e22) * t;
    e23 += (m.e23 - e23) * t;
  }

  inline float det() const {
    float a_ = e22 * e33 - e32 * e23, b_ = e12 * e33 - e32 * e13,
          c_ = e12 * e23 - e22 * e13;
    float d_ = e02 * e33 - e32 * e03, e_ = e02 * e23 - e22 * e03,
          f_ = e02 * e13 - e12 * e03;

    return e00 * (e11 * a_ - e21 * b_ + e31 * c_) -
           e10 * (e01 * a_ - e21 * d_ + e31 * e_) +
           e20 * (e01 * b_ - e11 * d_ + e31 * f_) -
           e30 * (e01 * c_ - e11 * e_ + e21 * f_);
  }

  inline mat4 inverse() const {
    mat4 r;

    float idet = 1.0f / det();
    float a_ = e22 * e33 - e32 * e23, b_ = e12 * e33 - e32 * e13,
          c_ = e12 * e23 - e22 * e13;
    float d_ = e02 * e33 - e32 * e03, e_ = e02 * e23 - e22 * e03,
          f_ = e02 * e13 - e12 * e03;

    float g_ = e21 * e33 - e31 * e23, h_ = e11 * e33 - e31 * e13,
          i_ = e11 * e23 - e21 * e13;
    float l_ = e01 * e33 - e31 * e03, m_ = e01 * e23 - e21 * e03,
          n_ = e01 * e13 - e11 * e03;

    float o_ = e21 * e32 - e31 * e22, p_ = e11 * e32 - e31 * e12,
          q_ = e11 * e22 - e21 * e12;
    float r_ = e01 * e32 - e31 * e02, s_ = e01 * e22 - e21 * e02,
          t_ = e01 * e12 - e11 * e02;

    r.e00 = (e11 * a_ - e21 * b_ + e31 * c_) * idet;
    r.e01 = -(e01 * a_ - e21 * d_ + e31 * e_) * idet;
    r.e02 = (e01 * b_ - e11 * d_ + e31 * f_) * idet;
    r.e03 = -(e01 * c_ - e11 * e_ + e21 * f_) * idet;
    r.e10 = -(e10 * a_ - e20 * b_ + e30 * c_) * idet;
    r.e11 = (e00 * a_ - e20 * d_ + e30 * e_) * idet;
    r.e12 = -(e00 * b_ - e10 * d_ + e30 * f_) * idet;
    r.e13 = (e00 * c_ - e10 * e_ + e20 * f_) * idet;

    r.e20 = (e10 * g_ - e20 * h_ + e30 * i_) * idet;
    r.e21 = -(e00 * g_ - e20 * l_ + e30 * m_) * idet;
    r.e22 = (e00 * h_ - e10 * l_ + e30 * n_) * idet;
    r.e23 = -(e00 * i_ - e10 * m_ + e20 * n_) * idet;
    r.e30 = -(e10 * o_ - e20 * p_ + e30 * q_) * idet;
    r.e31 = (e00 * o_ - e20 * r_ + e30 * s_) * idet;
    r.e32 = -(e00 * p_ - e10 * r_ + e30 * t_) * idet;
    r.e33 = (e00 * q_ - e10 * s_ + e20 * t_) * idet;
    return r;
  }

  inline mat4 transpose() const {
    mat4 r;
    r.e00 = e00;
    r.e10 = e01;
    r.e20 = e02;
    r.e30 = e03;
    r.e01 = e10;
    r.e11 = e11;
    r.e21 = e12;
    r.e31 = e13;
    r.e02 = e20;
    r.e12 = e21;
    r.e22 = e22;
    r.e32 = e23;
    r.e03 = e30;
    r.e13 = e31;
    r.e23 = e32;
    r.e33 = e33;
    return r;
  }

  inline quat getRot() const {
    float t, s;
    t = 1.0f + e00 + e11 + e22;
    if (t > 0.0001f) {
      s = 0.5f / sqrtf(t);
      return quat((e21 - e12) * s, (e02 - e20) * s, (e10 - e01) * s, 0.25f / s);
    } else {
      if (e00 > e11 && e00 > e22) {
        s = 0.5f / sqrtf(1.0f + e00 - e11 - e22);
        return quat(0.25f / s, (e01 + e10) * s, (e02 + e20) * s,
                    (e21 - e12) * s);
      } else {
        if (e11 > e22) {
          s = 0.5f / sqrtf(1.0f - e00 + e11 - e22);
          return quat((e01 + e10) * s, 0.25f / s, (e12 + e21) * s,
                      (e02 - e20) * s);
        } else {
          s = 0.5f / sqrtf(1.0f - e00 - e11 + e22);
          return quat((e02 + e20) * s, (e12 + e21) * s, 0.25f / s,
                      (e10 - e01) * s);
        }
      }
    }
  }

  inline void setRot(const quat &rot) {
    float sx = rot.x * rot.x, sy = rot.y * rot.y, sz = rot.z * rot.z,
          sw = rot.w * rot.w, inv = 1.0f / (sx + sy + sz + sw);

    e00 = (sx - sy - sz + sw) * inv;
    e11 = (-sx + sy - sz + sw) * inv;
    e22 = (-sx - sy + sz + sw) * inv;
    inv *= 2.0f;

    float t1 = rot.x * rot.y;
    float t2 = rot.z * rot.w;
    e10 = (t1 + t2) * inv;
    e01 = (t1 - t2) * inv;

    t1 = rot.x * rot.z;
    t2 = rot.y * rot.w;
    e20 = (t1 - t2) * inv;
    e02 = (t1 + t2) * inv;

    t1 = rot.y * rot.z;
    t2 = rot.x * rot.w;
    e21 = (t1 + t2) * inv;
    e12 = (t1 - t2) * inv;
  }

  inline vec3 getScale() const {
    vec3 c1 = right().xyz();
    vec3 c2 = dir().xyz();
    vec3 c3 = up().xyz();
    return math::vec3(c1.length(), c2.length(), c3.length());
  }

  inline vec3 getPos() const { return offset().xyz(); }

  inline void setPos(const vec3 &pos) { offset().xyz() = pos; }

  inline math::mat3 mat3() {
    math::mat3 res;
    res.e00 = e00;
    res.e10 = e10;
    res.e20 = e20;
    res.e01 = e01;
    res.e11 = e11;
    res.e21 = e21;
    res.e02 = e02;
    res.e12 = e12;
    res.e22 = e22;
    return res;
  }
};

extern ENGINE_DATA const math::mat4 cMAT4_ZERO;
extern ENGINE_DATA const math::mat4 cMAT4_IDENTITY;

}  // namespace math

#endif
