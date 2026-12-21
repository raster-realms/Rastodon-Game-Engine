// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_SHAPES_CONVEXPOLY_H_
#define ENGINE_PHYSICS_SHAPES_CONVEXPOLY_H_

#include "../../math.h"
#include "../../platf.h"

#include "./shape.h"
#include "../utils/transform.h"

namespace physics {

  class contact_point_{
  public:
    contact_point_(): depth(0.0f) {}
    contact_point_(math::vec3 pnt, math::vec3 nrm, float dpth):
        point(pnt)
      , normal(nrm)
      , depth(dpth)
    {}
    math::vec3 point;
    math::vec3 normal;
    float depth;
  };

  class face_ {
  public:
    face_(
        _size anverts= 0
      , _size v0= cNPOS, _size v1= cNPOS, _size v2= cNPOS
      , _size v3= cNPOS, _size v4= cNPOS, _size v5= cNPOS
    ):
      nverts(anverts), nfacs(0)
    {
      for(int i= 0; i< 6; i++) { faces[i]= cNPOS; }

      vertices[0]= v0; vertices[1]= v1; vertices[2]= v2;
      vertices[3]= v3; vertices[4]= v4; vertices[5]= v5;
    }
    _size vertices[6];
    _size nverts;

    _size faces[6];
    _size nfacs;
    
    inline _size indexOfVert(_size vi) {
      for(int i= 0; i< nverts; i++) { if(vertices[i]== vi) return i; }
      return cNPOS;
    }
    
    inline _size indexOfFace(_size fi) {
      for(int i= 0; i< nfacs; i++) { if(faces[i]== fi) return i; }
      return cNPOS;
    }

    //face_ vertices[6];
    //_size nverts;
  };

  //A set of polygons describing a convex shape
  class convex_polyhedron: public shape
  {
  public:

    static void computeNormal(
        const math::vec3& va, const math::vec3& vb
      , const math::vec3& vc, math::vec3& target
    );
    static void project(
        convex_polyhedron* hull, const math::vec3& axis
      , const math::vec3& apos, const math::quat& aquat
      , float& resmax, float& resmin
    );

    convex_polyhedron(
        const math::vec3* apnts, _size npnts
      , const face_* afaces, _size nfaces
      , const math::vec3* aUnqAxes, _size naxis
    );

    virtual void calculateLocalInertia(float mass, math::vec3& target);
    virtual void updateBoundingSphereRadius();
    virtual float volume();

    void computeEdges();
    void computeNormals();
    void computeLocalAABB(math::vec3& aabbmin, math::vec3& aabbmax);
    void getFaceNormal(const _size i, math::vec3& target);

    //impl1
    void clipAgainstHull(
        const math::vec3& posA, const math::quat& quatA
      , convex_polyhedron* hullB
      , const math::vec3& posB, const math::quat& quatB
      , const math::vec3& separatingNormal
      , float minDist, float maxDist
      , structs::list<contact_point_>& result
    );
    bool findSeparatingAxis(
        convex_polyhedron* hullB
      , const math::vec3& posA, const math::quat& quatA
      , const math::vec3& posB, const math::quat& quatB
      , math::vec3& target
      , structs::list<_size>* faceListA, structs::list<_size>* faceListB
    );
    bool testSepAxis(
        const math::vec3& axis, convex_polyhedron* hullB
      , const math::vec3& posA, const math::quat& quatA
      , const math::vec3& posB, const math::quat& quatB
      , float& resd
    );
    float getPlaneConstantOfFace(_size facei);
    void clipFaceAgainstHull(
        const math::vec3& separatingNormal
      , const math::vec3& posA, const math::quat& quatA
      , structs::list<math::vec3>& worldVertsB1
      , float& minDist, float& maxDist
      , structs::list<contact_point_>& result
    );

    //impl2
    void clipFaceAgainstPlane(
        structs::list<math::vec3>& inVertices
      , structs::list<math::vec3>& outVertices
      , const math::vec3& planeNormal
      , const float planeConstant
    );
    void computeWorldVertices(const math::vec3& apos, const math::quat& aquat);
    void computeWorldFaceNormals(const math::quat& aquat);

    virtual void calculateWorldAABB(
        const math::vec3& apos, const math::quat& aquat
      , math::vec3& min, math::vec3& max
    );
    math::vec3 getAveragePointLocal();
    void transformAllPoints(math::vec3* aoffs= NULL, math::quat* aquat= NULL);
    bool pointIsInside(const math::vec3& p);

    //properties
    structs::list<math::vec3> vertices, worldVertices;
    bool worldVerticesNeedsUpdate;

    structs::list<face_> faces;
    structs::list<math::vec3> faceNormals, worldFaceNormals;

    bool worldFaceNormalsNeedsUpdate;

    structs::list<math::vec3> uniqueEdges;
    structs::list<math::vec3> uniqueAxes;
  };

}

#endif