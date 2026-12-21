#include "./obb.h"
#include "./aabb.h"

namespace geom {

obb::obb()
  : geom::aBOX()
  , geom::convex_collider()
{
  set_vertices(-math::vec3(1.0), math::vec3(1.0));
}
obb::obb(const math::vec3& vMin, const math::vec3& vMax)
  : geom::aBOX()
  , geom::convex_collider()
{
  set_vertices(vMin, vMax);
}
obb::obb(const math::basis& basis, const math::vec3& size)
  : geom::aBOX()
  , geom::convex_collider(basis)
{
  set_vertices(-size * 0.5, size * 0.5);
}
obb::obb(const obb& oth)
  : geom::aBOX()
  , geom::convex_collider(oth)
{
  set_vertices(oth.vmin(), oth.vmax());
}

obb::~obb() {}

const math::vec3
obb::operator[](uint32 index) const
{
  ASSERT(index >= 0 && index <= 7);

  const math::vec3& _min = basis * m_ovmin;
  const math::vec3& _max = basis * m_ovmax;

  switch (index) {
    case 0:
      return _min;
    case 1:
      return _max;
    case 2:
      return math::vec3(_min.x, _max.y, _max.z);
    case 3:
      return math::vec3(_max.x, _min.y, _max.z);
    case 4:
      return math::vec3(_min.x, _min.y, _max.z);
    case 5:
      return math::vec3(_max.x, _max.y, _min.z);
    case 6:
      return math::vec3(_min.x, _max.y, _min.z);
    case 7:
      return math::vec3(_max.x, _min.y, _min.z);
  }
  return _min;
}

void
obb::translate(const math::vec3& offset)
{
  basis.translate(offset);
  // update_vertices();
}

/*void obb::set_basis(const math::basis& basis, const math::vec3& scale)
{
  collider::set_basis(basis, scale);
  update_vertices();
}*/

const geom::aabb&
obb::aabb()
{
  recalc_aabb();
  return m_aabb;
}

void
obb::set_vertices(const math::vec3& vmin, const math::vec3& vmax)
{
  m_ovmin = vmin;
  m_ovmax = vmax;
  // update_vertices();
}

/*void obb::update_vertices()
{
  m_vmin= m_basis*m_ovmin;
  m_vmax= m_basis*m_ovmax;
}*/

void
obb::recalc_aabb()
{
  // update aabb
  m_aabb = geom::aabb((*this)[0], (*this)[1]);
}

math::vec3
obb::support(const math::vec3& dir) const
{
  math::vec3 invdir = basis.invrot() * dir; // find support in model space

  math::vec3 min_ = m_ovmin; //*basis.scale();
  math::vec3 max_ = m_ovmax; //*basis.scale();

  math::vec3 result;
  result.x = (invdir.x > 0) ? max_.x : min_.x;
  result.y = (invdir.y > 0) ? max_.y : min_.y;
  result.z = (invdir.z > 0) ? max_.z : min_.z;

  return basis * result; // basis.rot()*(result*basis.scale())+ basis.pos();
}

math::vec3
obb::clossest_point(const math::vec3& point)
{
  math::vec3 d = basis.invrot() * (point - basis.pos());
  math::vec3 q = cVEC_ZERO;

  math::vec3 basis_ax[3] = {
    cGLOBAL_VEC_SIDE // box0.basis.right()
    ,
    cGLOBAL_VEC_FORWARD // box0.basis.dir()
    ,
    cGLOBAL_VEC_UP // box0.basis.up()
  };

  for (int i = 0; i < 3; i++) {
    float dist = d.dot(basis_ax[i]);

    if (dist > half_length()[i])
      dist = half_length()[i];
    if (dist < -half_length()[i])
      dist = -half_length()[i];

    q += basis_ax[i] * dist; // box0.m_u[i];
  }
  q = basis.rot() * q + basis.pos();
  return q;
}

/*math::vec3 obb::clossest_point(const math::vec3& p)
{
  math::vec3 locl_ = (basis.invrot() * (p - basis.pos()))*1.01;
  math::vec3 n_= (locl_).normal();

  math::vec3 min_= m_ovmin*basis.scale()*1.01;
  math::vec3 max_= m_ovmax*basis.scale()*1.01;

  locl_ = math::vec3(
    math::clamp<float>(locl_.x, min_.x, max_.x),
    math::clamp<float>(locl_.y, min_.y, max_.y),
    math::clamp<float>(locl_.z, min_.z, max_.z)
  );
  return basis.rot()*locl_+basis.pos();
}*/

math::vec3
obb::surf_normal(const math::vec3& locat)
{
  math::vec3 locl_ = basis.invrot() * (locat - basis.pos());
  // compute normal
  math::vec3 surfNormal =
    locl_ * 1.75; // scaling improves(int) results greatly! duno about that ???

  static const float skinBias = 1.002;

  math::vec3 ln_ = basis.scale() * (m_ovmax - m_ovmin) * 0.5;
  math::vec3 vec_ =
    math::vec3((int)((surfNormal.x * skinBias) /
                     (ln_.x)), // half length hard coded for player box
               (int)((surfNormal.y * skinBias) / (ln_.y)),
               (int)((surfNormal.z * skinBias) / (ln_.z)));
  return (basis.rot() * ((vec_.length2() < cEPS_E5) ? surfNormal : vec_))
    .normal();
}

geom::aabb
obb::aabound()
{
  math::vec3 max_ = m_ovmax;
  math::vec3 min_ = m_ovmin;
  geom::aabb _aabb = geom::aabb(min_, max_);

  _aabb = _aabb * basis.scale();
  _aabb = _aabb * basis.rot();
  _aabb.translate(basis.pos());
  _aabb.collider = this;
  return _aabb;
}

bool
obb::raycast(const geom::ray& ray,
             const geom::collider* self,
             geom::raycast_res& res)
{
  res.reset();
  if (!is_active) {
    return false;
  }

  // math::basis invr_= basis.inverse();
  // math::quat invrot_= basis.invrot();
  // math::mat3 invs_= basis.scale().inverse();
  geom::ray locl_ = ray / basis; // geom::ray(invr_*ray.o, invrot_*ray.d);
  // locl_.o= invs_*locl_.o;
  // locl_.d= (invs_*locl_.d).normal();
  math::vec3 max_ = m_ovmax;
  math::vec3 min_ = m_ovmin;
  geom::aabb _aabb = geom::aabb(min_, max_);

  float len_ = cINF;
  math::vec3 norm_;
  if (_aabb.intersects(locl_, len_, norm_)) {
    res.coll = this;
    res.mcoll = this;
    res.distance = len_;

    res.normal = basis.rot() * norm_;
    return true;
  }
  return false;
}
}

/*
  CLOSEST POINT JUNK
  ===

    //locl_ = n_ * cEPS_E4;

    math::vec3 bounds[2] = { min_, max_ };
    bool rsign[3] = {
        locl_.x < 0.0f
      , locl_.y < 0.0f
      , locl_.z < 0.0f
    };
    float tmin, tmax, tymin, tymax, tzmin, tzmax;

    tmin = (bounds[rsign[0]].x - locl_.x) / n_.x;
    tmax = (bounds[1 - rsign[0]].x - locl_.x) / n_.x;
    tymin = (bounds[rsign[1]].y - locl_.y) / n_.y;
    tymax = (bounds[1 - rsign[1]].y - locl_.y) / n_.y;

    //if ((tmin > tymax) || (tymin > tmax))
      //return false;
    if (tymin >= tmin)
      tmin = tymin;
    if (tymax <= tmax)
      tmax = tymax;

    tzmin = (bounds[rsign[2]].z - locl_.z) / n_.z;
    tzmax = (bounds[1 - rsign[2]].z - locl_.z) / n_.z;

    //if ((tmin > tzmax) || (tzmin > tmax))
      //return false;
    if (tzmin >= tmin)
      tmin = tzmin;
    if (tzmax <= tmax)
      tmax = tzmax;

    //return true;

    return (m_orient* ((n_*(tmax*1.00000005f)))) + m_pos;
*/
/*
  math::vec3 obb::clossest_point(const math::vec3& p)
{
  math::vec3 locl_ = m_invOrient * ((p - m_pos));
  math::vec3 hlen_ = m_scale * (m_ovmax - m_ovmin) * 0.5001;
  math::vec3 loc_p = locl_;
  if (math::fabs(locl_.x) > math::fabs(locl_.y) && math::fabs(locl_.x) >
math::fabs(locl_.z)) loc_p.x = hlen_.x * math::sign(locl_.x); else
if(math::fabs(locl_.y)> math::fabs(locl_.x) && math::fabs(locl_.y)>
math::fabs(locl_.z)) loc_p.y= hlen_.y * math::sign(locl_.y); else loc_p.z=
hlen_.z*math::sign(locl_.z);
  //math::vec3 min_= m_scale*m_ovmin;
  //math::vec3 max_= m_scale*m_ovmax;
  //loc_p *= 1.005;
  math::vec3 loc_p2= math::vec3(
    math::clamp<float>(loc_p.x, -hlen_.x, hlen_.x),
    math::clamp<float>(loc_p.y, -hlen_.y, hlen_.y),
    math::clamp<float>(loc_p.z, -hlen_.z, hlen_.z)
  );
  return (m_orient* loc_p2)+m_pos;
}
*/