#ifndef ENGINE_MATH_BASIS_H_
#define ENGINE_MATH_BASIS_H_

#include "./mat3.h"
#include "./mat4.h"
#include "./quat.h"

namespace math {

  class pos_rot_scal
  {
  public:
    math::vec3 pos;
    math::quat rot;
    math::mat3 scale;
  };

  class basis
  {
  private:
    math::vec3 m_pos;
    math::quat m_rot;
    math::quat m_invrot;
    math::mat3 m_scale;

  public:
    float w;

    inline basis() { identity(); }
    inline basis(const vec3 &pos): m_pos(pos), m_scale(cVEC_ONE), w(1.0f) { set_rot(quat(0, 0, 0, 1)); }
    inline basis(const vec3 &pos, const quat &rot): m_pos(pos), m_scale(cVEC_ONE), w(1.0f) { set_rot(rot); }
    inline basis(const vec3 &pos, const quat &rot, const math::mat3& scal): m_pos(pos), m_scale(scal), w(1.0f) { set_rot(rot); }
    inline basis(const basis &other): m_pos(other.pos()), m_scale(other.m_scale), w(1.0f) { set_rot(other.rot()); }
    inline basis(const mat4 &matrix): m_pos(matrix.getPos()), m_scale(matrix.getScale()), w(1.0f) { set_rot(matrix.getRot().normal()); }

    inline const math::vec3& pos() const { return m_pos; }
    inline const math::quat& rot() const { return m_rot; }
    inline const math::mat3 scale() const { return m_scale; }

    inline const math::quat& invrot() const { return m_invrot; }

    inline bool operator != (const basis& b) const
    {
      return !(m_pos == b.m_pos && m_rot == b.m_rot && m_scale == b.m_scale);
    }

    inline void identity()
    {
      set_rot(quat(0, 0, 0, 1));
      m_pos = cVEC_ZERO;
      m_scale= math::mat3(cVEC_ONE);
      w= 1.0f;
    }

    inline math::vec3 scale_vec(const math::vec3& v) const { return m_scale*v; }

    inline math::vec3 transf_vec(const math::vec3& v) const { return m_rot*scale_vec(v) + m_pos; }//math::vec3 res_= v;

    inline basis operator * (const basis &other) const
    {
      math::mat3 scal_= m_scale;//math::mat3();
      //scal_.identity();
      //scal_.set_rot(m_rot);
      //scal_= scal_*m_scale;
      math::mat3 scalres_= math::mat3();
      scalres_.identity();
      scalres_.set_rot(other.rot());
      scalres_= scalres_*other.m_scale;

      math::quat newrot_= m_rot*other.rot();
      newrot_.normalize();

      math::mat3 newscal_= scal_*scalres_;
      math::mat3 reverse_= mat3(cVEC_ONE);
      reverse_.set_rot(other.invrot());
      newscal_= reverse_*newscal_;

      return basis(transf_vec(other.pos()), newrot_, newscal_);
    }

    inline basis operator * (const math::mat4& trans) const
    {
      math::vec3 nrm_= trans*up();
      math::vec3 rght, dir;
      math::basis bas;
      math::vec2_basis(nrm_, dir, rght);
      bas.set(dir, nrm_, rght);
      return bas;
    }

    inline vec3 operator * (const vec3 &v) const { return transf_vec(v); }

    inline basis inverse() const
    {
      quat q_ = m_rot.inverse();
      math::mat3 invpos_ = m_scale.inverse();
      math::mat3 rotmat;
      rotmat.identity();
      rotmat.set_rot(m_rot);
      math::mat3 rotmat_inv;
      rotmat_inv.identity();
      rotmat_inv.set_rot(q_);
      math::mat3 invscal_ = rotmat * invpos_ * rotmat_inv;
      return basis(-(invpos_ * (q_ * m_pos)), q_, invscal_);
    }

    inline void translate(const vec3 &v) { m_pos += v; }
    inline void rotate(const quat &q) { set_rot(m_rot * q); }
    inline void set_pos(const math::vec3& pos) { m_pos= pos; }

    inline void set_rot(const quat& q) { m_rot= q; m_invrot= q.conjugate(); }

    inline void get_basis_vecs(math::vec3& rightvec, math::vec3& dirvec, math::vec3& upvec)
    {
      rightvec= (m_rot*cGLOBAL_VEC_SIDE);
      dirvec= (m_rot*cGLOBAL_VEC_FORWARD);
      upvec= (m_rot*cGLOBAL_VEC_UP);
    }

    inline math::vec3 right() const { return (m_rot*cGLOBAL_VEC_SIDE); }
    inline math::vec3 dir() const { return (m_rot*cGLOBAL_VEC_FORWARD); }
    inline math::vec3 up() const { return (m_rot*cGLOBAL_VEC_UP); }

    inline void set_scale(const math::mat3& scal) { m_scale= scal; }

    inline void set(const math::vec3& vd)
    {
      math::vec3 vr_= cGLOBAL_VEC_UP.cross(vd);
      MATH_ASSERT(vr_.length2()> cEPS_E4);
      math::vec3 vu_= vd.cross(vr_);
      set(vd, vu_, vu_.cross(vd));
    }

    inline void set(const math::vec3& vd, const math::vec3& vu, const math::vec3& vr)
    {
      const float eps__= 1e-2;
      //m_dir= vd; m_up= vu; m_right= vr;

      MATH_ASSERT(vu.dot(vr) < eps__);
      MATH_ASSERT(vu.dot(vd) < eps__);
      MATH_ASSERT(vd.dot(vr) < eps__);

      //constr transf matrix
      math::mat4 rotmat;
      rotmat.identity();
      rotmat.dir()= vd;
      rotmat.right()= vr;
      rotmat.up()= vu;

      //recompute rot
      m_rot= rotmat.getRot();
      m_invrot= m_rot.conjugate();
    }

    inline basis lerp(const basis &other, float t) const
    {
      basis b;
      b.set_pos(m_pos.lerp(other.pos(), t));
      b.set_rot(m_rot.lerp(other.rot(), t));
      b.set_scale(m_scale.lerp(other.m_scale, t));
      return b;
    }

  };

}
#endif
