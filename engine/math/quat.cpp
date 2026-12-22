#include "./mat4.h"
#include "./quat.h"
#include "./basis.h"
#include "./functions.h"

#include <cmath>
#include <iostream>
#include <math.h>

namespace math
{
  
  quat rot_xyz(const vec3 &angle) {
    mat4 m;
    m.identity();
    m.rotateYXZ(angle);
    return m.getRot();
  }

  quat lerp_angle(const vec3 &a, const vec3 &b, float t) { // TODO: optimization
    return rot_xyz(a).lerp(rot_xyz(b), t);//.normal();
  }

  quat look_rot(const math::basis& basis)
  {
    math::vec3 vector = basis.dir();//Vector3.Normalize(forward);
    math::vec3 vector2 = basis.right();//Vector3.Normalize(Vector3.Cross(up, vector));
    math::vec3 vector3 = basis.up();//Vector3.Cross(vector, vector2);
    float m00= vector2.x, m01 = vector2.y , m02 = vector2.z
      , m10 = vector3.x, m11 = vector3.y, m12 = vector3.z
      , m20 = vector.x, m21 = vector.y, m22 = vector.z;

    float num8 = (m00 + m11) + m22;
    math::quat quaternion = math::quat();
    if(num8 > 0.0f)
    {
      float num = (float)sqrtf(num8 + 1.0f);
      quaternion.w = num * 0.5f;
      num = 0.5f / num;
      quaternion.x = (m12 - m21) * num;
      quaternion.y = (m20 - m02) * num;
      quaternion.z = (m01 - m10) * num;
      return quaternion;
    }
    if ((m00 >= m11) && (m00 >= m22))
    {
      float num7 = (float)sqrtf(((1.0f + m00) - m11) - m22);
      float num4 = 0.5f / num7;
      quaternion.x = 0.5f * num7;
      quaternion.y = (m01 + m10) * num4;
      quaternion.z = (m02 + m20) * num4;
      quaternion.w = (m12 - m21) * num4;
      return quaternion;
    }
    if (m11 > m22)
    {
      float num6 = (float)sqrtf(((1.0f + m11) - m00) - m22);
      float num3 = 0.5f / num6;
      quaternion.x = (m10+ m01) * num3;
      quaternion.y = 0.5f * num6;
      quaternion.z = (m21 + m12) * num3;
      quaternion.w = (m20 - m02) * num3;
      return quaternion; 
    }

    float num5 = (float)sqrtf(((1.0f + m22) - m00) - m11);
    float num2 = 0.5f / num5;
    quaternion.x = (m20 + m02) * num2;
    quaternion.y = (m21 + m12) * num2;
    quaternion.z = 0.5f * num5;
    quaternion.w = (m01 - m10) * num2;
    return quaternion;
  }

  /*
  math::vec3 quat2_xyz(const math::quat& q)
  {
    math::vec3 angles;

    // roll (x-axis rotation)
    double sinr_cosp = 2 * (q.w * q.x + q.y * q.z);
    double cosr_cosp = 1 - 2 * (q.x * q.x + q.y * q.y);
    angles.x = math::atan2(sinr_cosp, cosr_cosp);

    // pitch (y-axis rotation)
    angles.y= 0.0f;
    double sinp = 2 * (q.w * q.y - q.z * q.x);
    if (math::fabs(sinp) >= 1.0)
      angles.y = math::sign(sinp)*(cPIo2); // use 90 degrees if out of range
    else
      angles.y = math::fast_arcsin(sinp);

    // yaw (z-axis rotation)
    double siny_cosp = 2 * (q.w * q.z + q.x * q.y);
    double cosy_cosp = 1 - 2 * (q.y * q.y + q.z * q.z);
    angles.z = math::atan2(siny_cosp, cosy_cosp);

    return angles;
  }*/
  float NormalizeAngle(float angle)
  {
    while (angle> 360) angle -= 360;
    while (angle< 0) angle += 360;
    return angle;
  }

  math::vec3 NormalizeAngles(math::vec3 angles)
  {
    angles.x = NormalizeAngle(angles.x);
    angles.y = NormalizeAngle(angles.y);
    angles.z = NormalizeAngle(angles.z);
    return angles;
  }

  math::vec3 quat2_xyz(const math::quat& q)
  {
    float sqw = q.w * q.w;
    float sqx = q.x * q.x;
    float sqy = q.y * q.y;
    float sqz = q.z * q.z;
    float unit = sqx + sqy + sqz + sqw; // if normalised is one, otherwise is correction factor
    float test = q.x * q.w - q.y * q.z;
    math::vec3 v;

    if (test>0.4995f*unit) { // singularity at north pole
      v.y = 2.0f * std::atan2(q.y, q.x);
      v.x = cPIo2;
      v.z = 0.0f;
      return NormalizeAngles (v * cRAD2DEG);
    }
    if (test<-0.4995f*unit) { // singularity at south pole
      v.y = -2.0f * std::atan2(q.y, q.x);
      v.x = -cPIo2;
      v.z = 0;
      return NormalizeAngles(v * cRAD2DEG);
    }
    math::quat q2 = math::quat(q.w, q.z, q.x, q.y);
    v.y = (float)std::atan2(2.0 * q2.x * q2.w + 2.0 * q2.y * q2.z, 1 - 2.0 * (q2.z * q2.z + q2.w * q2.w));     // Yaw
    v.x = (float)std::asin(2.0 * (q2.x * q2.z - q2.w * q2.y));                             // Pitch
    v.z = (float)std::atan2(2.0 * q2.x * q2.y + 2.0 * q2.z * q2.w, 1 - 2.0 * (q2.y * q2.y + q2.z * q2.z));      // Roll
    return NormalizeAngles(v * cRAD2DEG);//*cDEG2RAD;
  }
}
