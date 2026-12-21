// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "./box.h"
#include "./shape.h"

namespace physics {

  box::box(const math::vec3& hextend):
      shape(shape::shape_type::BOX)
    , halfExtents(hextend)
    , convexPolyhedronRepresentation(NULL)
  {
    //convexPolyhedronRepresentation= convex_polyhedron();
    updateConvexPolyhedronRepresentation();
    updateBoundingSphereRadius();
  }

  box::~box() { mSAFE_DELETE(convexPolyhedronRepresentation); }

  void box::updateConvexPolyhedronRepresentation()
  {
    float sx = halfExtents.x;
    float sy = halfExtents.y;
    float sz = halfExtents.z;
    //float V =  Vec3;

    math::vec3 vertices[8]=
    {
      math::vec3(-sx,-sy,-sz),
      math::vec3( sx,-sy,-sz),
      math::vec3( sx, sy,-sz),
      math::vec3(-sx, sy,-sz),
      math::vec3(-sx,-sy, sz),
      math::vec3( sx,-sy, sz),
      math::vec3( sx, sy, sz),
      math::vec3(-sx, sy, sz)
    };

    face_ faces[6]= {
        face_(4   , 3, 2, 1, 0) // -z
      , face_(4   , 4, 5, 6, 7) // +z
      , face_(4   , 5, 4, 0, 1) // -y
      , face_(4   , 2, 3, 7, 6) // +y
      , face_(4   , 0, 4, 7, 3) // -x
      , face_(4   , 1, 2, 6, 5) // +x
    };

    math::vec3 axes[3]= {
      math::vec3(0.0, 0.0, 1.0),
      math::vec3(0.0, 1.0, 0.0),
      math::vec3(1.0, 0.0, 0.0)
    };

    convexPolyhedronRepresentation= new physics::convex_polyhedron(vertices, 8, faces, 6, axes, 3);
    convexPolyhedronRepresentation->material = material;
  }

  void box::updateBoundingSphereRadius() { boundingSphereRadius= halfExtents.length(); }
  void box::calculateLocalInertia(const float mass, math::vec3& target) { box::calculateInertia(halfExtents, mass, target); }
  void box::calculateInertia(const math::vec3& e, const float mass, math::vec3& target)
  {
    //var e = halfExtents;
    target.x= 1.0/12.0*mass*(2.0*e.y*2.0*e.y + 2.0*e.z*2.0*e.z);
    target.y= 1.0/12.0*mass*(2.0*e.x*2.0*e.x + 2.0*e.z*2.0*e.z);
    target.z= 1.0/12.0*mass*(2.0*e.y*2.0*e.y + 2.0*e.x*2.0*e.x);
  }

  //Get the box 6 side normals
  void box::getSideNormals(math::vec3* sixTargetVectors, const math::quat* quat)
  {
    math::vec3* sides= sixTargetVectors;
    math::vec3& ex= halfExtents;
    sides[0]= math::vec3(ex.x, 0.0, 0.0);
    sides[1]= math::vec3(0.0, ex.y, 0.0);
    sides[2]= math::vec3(0.0, 0.0, ex.z);
    sides[3]= math::vec3(-ex.x, 0.0, 0.0);
    sides[4]= math::vec3(0.0, -ex.y, 0.0);
    sides[5]= math::vec3(0.0, 0.0, -ex.z);

    if(quat == NULL) return;
    for(_size si= 0; si< 6; si++) { sides[si]= (*quat)*sides[si]; }
  }

  float box::volume()
  {
    return 8.0*halfExtents.x*halfExtents.y*halfExtents.z; //??? why the 8.0?
  }

  void box::forEachWorldCorner(const math::vec3& pos, const math::quat& quat, _vertex_callback callb)
  {
    static math::vec3 worldCornerTempPos= cVEC_ZERO;
    //static math::vec3 worldCornerTempNeg= cVEC_ZERO;

    math::vec3& e= halfExtents;
    math::vec3 corners[8] = {
        math::vec3(e.x,  e.y,  e.z)
      , math::vec3(-e.x,  e.y,  e.z)
      , math::vec3(-e.x, -e.y,  e.z)
      , math::vec3(-e.x, -e.y, -e.z)
      , math::vec3(e.x, -e.y, -e.z)
      , math::vec3(e.x,  e.y, -e.z)
      , math::vec3(-e.x,  e.y, -e.z)
      , math::vec3(e.x, -e.y,  e.z)
    };

    for(_size i=0; i< 8; i++)
    {
      worldCornerTempPos= math::vec3(corners[i][0], corners[i][1], corners[i][2]);
      worldCornerTempPos= quat*worldCornerTempPos;
      worldCornerTempPos= pos + worldCornerTempPos;
      callb(worldCornerTempPos);
    }
  }

  void box::calculateWorldAABB(const math::vec3& pos, const math::quat& quat, math::vec3& min, math::vec3& max)
  {
    static math::vec3 worldCornersTemp[8]= { cVEC_ZERO, cVEC_ZERO, cVEC_ZERO, cVEC_ZERO, cVEC_ZERO, cVEC_ZERO, cVEC_ZERO, cVEC_ZERO };

    math::vec3 e= halfExtents;
    worldCornersTemp[0]= math::vec3(e.x, e.y, e.z);
    worldCornersTemp[1]= math::vec3(-e.x,  e.y, e.z);
    worldCornersTemp[2]= math::vec3(-e.x, -e.y, e.z);
    worldCornersTemp[3]= math::vec3(-e.x, -e.y, -e.z);
    worldCornersTemp[4]= math::vec3(e.x, -e.y, -e.z);
    worldCornersTemp[5]= math::vec3(e.x,  e.y, -e.z);
    worldCornersTemp[6]= math::vec3(-e.x,  e.y, -e.z);
    worldCornersTemp[7]= math::vec3(e.x, -e.y,  e.z);

    math::vec3& wc= worldCornersTemp[0];

    wc= quat*wc;
    wc= pos + wc;
    max= wc;
    min= wc;
    for(_size i= 1; i< 8; i++)
    {
      math::vec3& wc = worldCornersTemp[i];
      wc= quat*wc;
      wc= pos + wc;
      float x = wc.x, y = wc.y, z = wc.z;

      if(x > max.x) { max.x = x; }
      if(y > max.y) { max.y = y; }
      if(z > max.z) { max.z = z; }

      if(x < min.x) { min.x = x; }
      if(y < min.y) { min.y = y; }
      if(z < min.z) { min.z = z; }
    }
  }

}