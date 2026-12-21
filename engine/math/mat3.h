#ifndef ENGINE_MATH_MAT3_H_
#define ENGINE_MATH_MAT3_H_

#include "./functions.h"
#include "./vec4.h"
#include "./vec3.h"
#include "./quat.h"

namespace math {

  class mat3
  {
  public:

    float e00, e10, e20,
          e01, e11, e21,
          e02, e12, e22;

    inline mat3() { set_zero(); }
    inline mat3(const math::vec3& diag)
    {
      set_zero();
      set_trace(diag);
    }
    inline mat3(float mat[9]):
      e00(mat[0]), e10(mat[1]), e20(mat[2]),//first col
      e01(mat[4]), e11(mat[5]), e21(mat[6]),//sec col
      e02(mat[8]), e12(mat[9]), e22(mat[10])//third col
    {}
    inline mat3(const math::mat3& oth):
      e00(oth.e00), e10(oth.e10), e20(oth.e20),//first col
      e01(oth.e01), e11(oth.e11), e21(oth.e21),//sec col
      e02(oth.e02), e12(oth.e12), e22(oth.e22)//third col
    {}

    inline vec3& right() const { return *((vec3*)&e00); }//first col
    inline vec3& dir() const { return *((vec3*)&e01); }//sec col
    inline vec3& up() const { return *((vec3*)&e02); }//third col

    inline void set_zero()
    {
      e00= 0.0; e10= 0.0; e20= 0.0;//first col
      e01= 0.0; e11= 0.0; e21= 0.0;//sec col
      e02= 0.0; e12= 0.0; e22= 0.0;//third col
    }
    inline void identity() { set_zero(); e00 = e11 = e22 = 1.0f; }

    inline void set_trace(const math::vec3& trs) { e00 = trs.x; e11 = trs.y; e22 = trs.z; }

    inline const math::vec3 get_trace() const { return math::vec3(e00, e11, e22); }

    inline bool operator == (const mat3& oth) const
    {
      return
        right() == oth.right()
        && dir() == oth.dir()
        && up() == oth.up();
    }
    inline bool operator != (const mat3& oth) const { return !((*this) == oth); }

    inline float det() const
    {
      return
          e00*(e11*e22 - e12*e21)
        - e10*(e01*e22 - e21*e02)
        + e20*(e01*e12 - e11*e02);
    }

    inline math::mat3 inverse() const
    {
      //column is first
      float det_= det();
      double invdet= 1.0/det_;

      math::mat3 minv; // inverse of matrix m
      minv.e00= (e11*e22 - e12*e21)*invdet;
      minv.e10= (e20*e12 - e10*e22)*invdet;
      minv.e20= (e10*e21 - e20*e11)*invdet;

      minv.e01= (e21*e02 - e01*e22)*invdet;
      minv.e11= (e00*e22 - e20*e02)*invdet;
      minv.e21= (e01*e20 - e00*e21)*invdet;

      minv.e02= (e01*e12 - e02*e11)*invdet;
      minv.e12= (e02*e10 - e00*e12)*invdet;
      minv.e22= (e00*e11 - e01*e10)*invdet;

      return minv;
    }

    inline math::mat3 transpose() const
    {
      mat3 r;
      r.e00= e00; r.e10= e01; r.e20= e02;
      r.e01= e10; r.e11= e11; r.e21= e12;
      r.e02= e20; r.e12= e21; r.e22= e22;
      return r;
    }

    inline math::mat3 lerp(const math::mat3& m, const float t) const
    {
      if (t<= 0.0) return *this;
      if (t>= 1.0) return m;
      math::mat3 lerped_= math::mat3();

      lerped_.right()= right().lerp(m.right(), t);
      lerped_.dir()= dir().lerp(m.dir(), t);
      lerped_.up()= up().lerp(m.up(), t);
      return lerped_;
    }

    inline vec3 operator * (const vec3 &v) const
    {
      return vec3(
        e00*v.x + e01*v.y + e02*v.z,
        e10*v.x + e11*v.y + e12*v.z,
        e20*v.x + e21*v.y + e22*v.z
      );
    }

    inline mat3 operator * (const mat3 &m) const
    {
      mat3 r;
      r.e00 = e00 * m.e00 + e01 * m.e10 + e02 * m.e20;
      r.e10 = e10 * m.e00 + e11 * m.e10 + e12 * m.e20;
      r.e20 = e20 * m.e00 + e21 * m.e10 + e22 * m.e20;

      r.e01 = e00 * m.e01 + e01 * m.e11 + e02 * m.e21;
      r.e11 = e10 * m.e01 + e11 * m.e11 + e12 * m.e21;
      r.e21 = e20 * m.e01 + e21 * m.e11 + e22 * m.e21;

      r.e02 = e00 * m.e02 + e01 * m.e12 + e02 * m.e22;
      r.e12 = e10 * m.e02 + e11 * m.e12 + e12 * m.e22;
      r.e22 = e20 * m.e02 + e21 * m.e12 + e22 * m.e22;

      return r;
    }

    inline void scale(const vec3 &factor) {
      mat3 m;
      m.identity();
      m.e00 = factor.x;
      m.e11 = factor.y;
      m.e22 = factor.z;
      *this = *this * m;
    }

    inline vec3 getScale() const
    {
      vec3 c1= right();
      vec3 c2= dir();
      vec3 c3= up();
      return math::vec3(c1.length(), c2.length(), c3.length());
    }

    inline void set_rot(const math::quat& rot)
    {
      float sx = rot.x * rot.x,
          sy = rot.y * rot.y,
          sz = rot.z * rot.z,
          sw = rot.w * rot.w,
          inv = 1.0f / (sx + sy + sz + sw);

      e00 = ( sx - sy - sz + sw) * inv;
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

    inline quat get_rot() const {
      float t, s;
      t = 1.0f + e00 + e11 + e22;
      if (t > 0.0001f) { s = 0.5f/sqrtf(t); return quat((e21 - e12) * s, (e02 - e20) * s, (e10 - e01) * s, 0.25f/s); }
      else
      {
        if (e00 > e11 && e00 > e22) { s = 0.5f/sqrtf(1.0f + e00 - e11 - e22); return quat(0.25f/s, (e01 + e10) * s, (e02 + e20) * s, (e21 - e12) * s); }
        else
        {
          if (e11 > e22) { s = 0.5f/sqrtf(1.0f - e00 + e11 - e22); return quat((e01 + e10) * s, 0.25f/s, (e12 + e21) * s, (e02 - e20) * s); }
          else { s = 0.5f/sqrtf(1.0f - e00 - e11 + e22); return quat((e02 + e20) * s, (e12 + e21) * s, 0.25f/s, (e10 - e01) * s); }
        }
      }
    }

    /*inline void scale(const vec3 &factor)
    {
      mat3 m;
      m.set_trace(factor);
      *this = *this * m;
    }*/

    /*inline math::vec3 vmult(const math::vec3& v, math::vec3* target= NULL)
    {
      math::vec3 targ__= (*this)*v;
      //TODO: remove target
      if(target != NULL)
      {
        target->x= targ__.x;
        target->y= targ__.y;
        target->z= targ__.z;
      }
      return targ__;
    }*/

    /*
    //TODO: Double check the methods below, because I think they are set to work with row-major, and I want to work in column major
    inline void smult(const float s)
    {
      for(int i= 0; i< 9; i++) { e[i]*= s; }
    }

    inline math::mat3 mmult(const math::mat3& m, math::mat3* target= NULL)
    {
      math::mat3 r= mat3();
      if(target != NULL) { target->setZero(); }
      for(int i= 0; i<3; i++) {
        for(int j= 0; j<3; j++) {
          float sum = 0.0;
          for(int k=0; k<3; k++) {
            sum += m.e[i+k*3]*e[k+j*3];
          }
          r.e[i+j*3] = sum;

          //TODO: remove target
          if(target != NULL) {
            target->e[i+j*3] = sum;
          }
        }
      }
      return r;
    }

    inline math::mat3 scale(const math::vec3& v, math::mat3* target= NULL)
    {
      math::mat3 t;
      for(int i= 0; i< 3; i++) {
        t.e[3*i + 0] = v.x * e[3*i + 0];
        t.e[3*i + 1] = v.y * e[3*i + 1];
        t.e[3*i + 2] = v.z * e[3*i + 2];

        //TODO: remove target
        if(target != NULL) {
          target->e[3*i + 0]= t.e[3*i + 0];
          target->e[3*i + 1]= t.e[3*i + 1];
          target->e[3*i + 2]= t.e[3*i + 2];
        }
      }
      return t;
    }

    //Solve Ax= b
    //TODO: double check
    inline math::vec3 solve(const math::vec3& b, math::vec3* target= NULL)
    {
      math::vec3 x_;
      
      //construct equations
      const int nr= 3;//num rows
      const int nc= 4;//num cols
      float eqns[nr*nc]= {};
      for(int i= 0; i< nr*nc; i++) { eqns[i]= 0.0f; }

      int i,j;
      for(i= 0; i< 3; i++) {
        for(j= 0; j< 3; j++) {
          eqns[i+nc*j] = e[i+3*j];
        }
      }
      eqns[3+4*0] = b.x;
      eqns[3+4*1] = b.y;
      eqns[3+4*2] = b.z;

      //Compute right upper triangular version of the matrix - Gauss elimination
      int n = 3, k = n, np= 0;
      int kp = 4; // num rows
      int p= 0;//, els;
      do {
        i = k - n;
        if (math::fabsf(eqns[i+nc*i]) < cEPS_E5) {
          // the pivot is null, swap lines
          for (j = i + 1; j < k; j++) {
            if (math::fabsf(eqns[i+nc*j]) > cEPS_E5) {
              np = kp;
              do {  // do ligne( i ) = ligne( i ) + ligne( k )
                p = kp - np;
                eqns[p+nc*i] += eqns[p+nc*j];
              } while (--np);
              break;
            }
          }
        }
        if (math::fabsf(eqns[i+nc*i]) > cEPS_E5) {
          for (j = i + 1; j < k; j++) {
            float multiplier = eqns[i+nc*j]/eqns[i+nc*i];
            np = kp;
            do {
              // do ligne( k ) = ligne( k ) - multiplier * ligne( i )
              p = kp - np;
              eqns[p+nc*j]= (p <= i) ? 0.0f: eqns[p+nc*j] - eqns[p+nc*i] * multiplier;
            } while (--np);
          }
        }
      } while (--n);

      //Get the solution
      x_.z = eqns[2*nc+3]/eqns[2*nc+2];
      x_.y = (eqns[1*nc+3]-eqns[1*nc+2]*x_.z)/eqns[1*nc+1];
      x_.x = (eqns[0*nc+3]-eqns[0*nc+2]*x_.z-eqns[0*nc+1]*x_.y)/eqns[0*nc+0];

      //Validate solution
      LASSERT(!(is_nan(x_.x) || is_nan(x_.y) || is_nan(x_.z) || x_.x == cINF || x_.y== cINF || x_.z== cINF), "Failed to solve linear 3 equation! Results: [0: %f, 1: %f, 2: %f]", x_.x, x_.y, x_.z);

      //TODO: remove target
      if(target != NULL) {
        target->x= x_.x;
        target->y= x_.y;
        target->z= x_.z;
      }
      return x_;
    }

    inline float getElement(const int row, const int col, float* setval= NULL)
    {
      if(setval != NULL) { e[col+3*row]= *setval; }
      return e[col+3*row];
    }

    //TODO: turn into operator overload
    inline math::mat3* copy(const math::mat3& source)
    {
      for(int i= 0; i< 9; i++) { e[i] = source.e[i]; }
      return this;
    }

    inline math::mat3 reverse(math::mat3* target= NULL)
    {
      math::mat3 t_= math::mat3();

      //Construct equations
      const uint32 nr= 3;//num rows
      const uint32 nc= 6;//num cols
      float eqns[nr*nc]= {};
      for(uint32 i= 0; i< nr*nc; i++){ eqns[i] = 0.0f; }
      uint32 i, j;
      for(i= 0; i< 3; i++) {
        for(j= 0; j< 3; j++) { eqns[i+nc*j] = e[i+3*j]; }
      }

      eqns[3+6*0] = 1.0f; eqns[3+6*1] = 0.0f; eqns[3+6*2] = 0.0f;
      eqns[4+6*0] = 0.0f; eqns[4+6*1] = 1.0f; eqns[4+6*2] = 0.0f;
      eqns[5+6*0] = 0.0f; eqns[5+6*1] = 0.0f; eqns[5+6*2] = 1.0f;

      //Compute right upper triangular version of the matrix - Gauss elimination
      uint32 n = 3, k = n, np;
      uint32 kp = nc; // num rows
      float p= 0.0f;
      do {
        i = k - n;
        if (math::fabsf(eqns[i+nc*i]) < cEPS_E5)
        {
          //the pivot is null, swap lines
          for (j = i + 1; j < k; j++) {
            if (math::fabsf(eqns[i+nc*j]) > cEPS_E5) {
              np = kp;
              do {
                //do line( i ) = line( i ) + line( k )
                _size p_ = kp - np;
                eqns[p_ + nc*i] += eqns[p_ + nc*j];
              } while(--np);
              break;
            }
          }
        }
        if (math::fabsf(eqns[i+nc*i]) > cEPS_E5) {
          for (j = i + 1; j < k; j++) {
            float multiplier = eqns[i+nc*j]/eqns[i+nc*i];
            np = kp;
            do { // do line( k ) = line( k ) - multiplier * line( i )
              _size p_ = kp - np;
              eqns[p_ + nc*j] =
                (p_ <= i) ? 0: eqns[p_ + nc*j] - eqns[p_ + nc*i] * multiplier;
            } while (--np);
          }
        }
      } while (--n);

      // eliminate the upper left triangle of the matrix
      i = 2;
      do {
        j = i-1;
        do {
          float multiplier = eqns[i+nc*j]/eqns[i+nc*i];
          np = nc;
          do {
            _size p_ = nc - np;
            eqns[p_ + nc*j] =  eqns[p_ + nc*j] - eqns[p_ + nc*i] * multiplier;
          } while (--np);
        } while (j--);
      } while (--i);

      // operations on the diagonal
      i = 2;
      do {
        float multiplier = 1.0f/eqns[i+nc*i];
        np = nc;
        do {
          _size p_ = nc - np;
          eqns[p_ + nc*i]= eqns[p_ + nc*i]*multiplier;
        } while (--np);
      } while (i--);

      i = 2;
      do {
        j = 2;
        do {
          p = eqns[nr+j+nc*i];
          MATH_ASSERT(!(math::is_nan(p) || p == cINF));//Failed to reverse [%s]
          t_.getElement(i, j, &p);

        } while (j--);
      } while (i--);

      if(target != NULL) { target->copy(t_); }
      return t_;
    }
    */

  };

}

#endif
