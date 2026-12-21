// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "../../scene.h"
#include "../utils/functions.h"
#include "./convexpoly.h"

namespace physics {

static bool
vec3_is_finite(const math::vec3& v)
{
  return v.x == v.x && v.y == v.y && v.z == v.z;
}

void
convex_polyhedron::clipAgainstHull(const math::vec3& posA,
                                  const math::quat& quatA,
                                  convex_polyhedron* hullB,
                                  const math::vec3& posB,
                                  const math::quat& quatB,
                                  const math::vec3& separatingNormal,
                                  float minDist,
                                  float maxDist,
                                  structs::list<contact_point_>& result)
{
  ASSERT(hullB != NULL);
  if (!vec3_is_finite(separatingNormal) ||
      separatingNormal.length2() < 1e-12f) {
    return;
  }
  static math::vec3 WorldNormal = cVEC_ZERO;
  convex_polyhedron* hullA = this;
  float curMaxDist = maxDist;
  _size closestFaceB = cNPOS;
  float dmax = -cFLOAT_LARGEST; // Number.MAX_VALUE;

  for (_size face = 0; face < hullB->faces.size(); face++) {
    WorldNormal = hullB->faceNormals[face];
    WorldNormal = quatB * WorldNormal;
    // posB.vadd(WorldNormal,WorldNormal);
    float d = WorldNormal.dot(separatingNormal);
    if (d > dmax) {
      dmax = d;
      closestFaceB = face;
    }
  }

  if (closestFaceB == cNPOS) {
    return;
  }

  structs::list<math::vec3> worldVertsB1;
  face_& polyB = hullB->faces[closestFaceB];
  _size numVertices = polyB.nverts;
  for (_size e0 = 0; e0 < numVertices; e0++) {
    math::vec3 worldb = math::vec3(hullB->vertices[polyB.vertices[e0]]);
    worldb = quatB * worldb;
    worldb = posB + worldb;
    worldVertsB1.push_back(worldb);
  }

  if (closestFaceB == cNPOS)
    return;

  clipFaceAgainstHull(
    separatingNormal, posA, quatA, worldVertsB1, minDist, maxDist, result);
}

// Find the separating axis between this hull and another
bool
convex_polyhedron::findSeparatingAxis(convex_polyhedron* hullB,
                                     const math::vec3& posA,
                                     const math::quat& quatA,
                                     const math::vec3& posB,
                                     const math::quat& quatB,
                                     math::vec3& target,
                                     structs::list<_size>* faceListA,
                                     structs::list<_size>* faceListB)
{
  ASSERT(hullB != NULL);

  math::vec3 faceANormalWS3 = cVEC_ZERO, Worldnormal1 = cVEC_ZERO,
             deltaC = cVEC_ZERO, worldEdge0 = cVEC_ZERO, worldEdge1 = cVEC_ZERO,
             Cross = cVEC_ZERO;

  float dmin = cFLOAT_LARGEST;
  convex_polyhedron* hullA = this;
  _size curPlaneTests = 0;

  if (hullA->uniqueAxes.size() == 0) {
    _size numFacesA = (faceListA != NULL)
                        ? faceListA->size()
                        : hullA->faces.size(); // facesA_->size();

    // Test face normals from hullA
    for (_size i = 0; i < numFacesA; i++) {
      _size fi = (faceListA != NULL) ? (*faceListA)[i] : i;

      // Get world face normal
      faceANormalWS3 = hullA->faceNormals[fi];
      faceANormalWS3 = quatA * faceANormalWS3;

      float d = 0.0f;
      bool dres =
        hullA->testSepAxis(faceANormalWS3, hullB, posA, quatA, posB, quatB, d);
      if (dres == false) {
        return false;
      }

      if (d < dmin) {
        dmin = d;
        target = faceANormalWS3;
      }
    }
  } else {
    // Test unique axes
    for (_size i = 0; i < hullA->uniqueAxes.size(); i++) {
      // Get world axis
      faceANormalWS3 = quatA * hullA->uniqueAxes[i];

      float d = 0.0f;
      bool dres =
        hullA->testSepAxis(faceANormalWS3, hullB, posA, quatA, posB, quatB, d);
      if (dres == false) {
        return false;
      }

      if (d < dmin) {
        dmin = d;
        target = faceANormalWS3;
      }
    }
  }

  if (hullB->uniqueAxes.size() == 0) {
    // Test face normals from hullB
    _size numFacesB =
      (faceListB != NULL) ? faceListB->size() : hullB->faces.size();
    for (_size i = 0; i < numFacesB; i++) {
      _size fi = (faceListB != NULL) ? (*faceListB)[i] : i;

      Worldnormal1 = hullB->faceNormals[fi];
      Worldnormal1 = quatB * Worldnormal1;
      curPlaneTests++;

      float d = 0.0f;
      bool dres =
        hullA->testSepAxis(Worldnormal1, hullB, posA, quatA, posB, quatB, d);
      if (dres == false) {
        return false;
      }

      if (d < dmin) {
        dmin = d;
        target = Worldnormal1;
      }
    }
  } else {
    // Test unique axes in B
    for (_size i = 0; i < hullB->uniqueAxes.size(); i++) {
      Worldnormal1 = quatB * hullB->uniqueAxes[i];
      curPlaneTests++;

      float d = 0.0f;
      bool dres =
        hullA->testSepAxis(Worldnormal1, hullB, posA, quatA, posB, quatB, d);
      if (dres == false) {
        return false;
      }

      if (d < dmin) {
        dmin = d;
        target = Worldnormal1;
      }
    }
  }

  // Test edges
  for (_size e0 = 0; e0 < hullA->uniqueEdges.size(); e0++) {
    // Get world edge
    worldEdge0 = quatA * hullA->uniqueEdges[e0];

    for (_size e1 = 0; e1 < hullB->uniqueEdges.size(); e1++) {
      // Get world edge 2
      worldEdge1 = quatB * hullB->uniqueEdges[e1];
      Cross = worldEdge0.cross(worldEdge1);

      // if(!Cross.almostZero())
      if (!almostEquals(Cross, cVEC_ZERO)) {
        Cross = Cross.normal();
        float dist = 0.0f;
        bool resd =
          hullA->testSepAxis(Cross, hullB, posA, quatA, posB, quatB, dist);
        if (resd == false) {
          return false;
        }
        if (dist < dmin) {
          dmin = dist;
          target = Cross;
        }
      }
    }
  }

  deltaC = posB - posA;
  if (deltaC.dot(target) > 0.0f) {
    target = -target;
  }

  if (!vec3_is_finite(target) || target.length2() < 1e-12f) {
    return false;
  }

  return true;
}

// Test separating axis against two hulls. Both hulls are projected onto the
// axis and the overlap size is returned if there is one.
bool
convex_polyhedron::testSepAxis(const math::vec3& axis,
                              convex_polyhedron* hullB,
                              const math::vec3& posA,
                              const math::quat& quatA,
                              const math::vec3& posB,
                              const math::quat& quatB,
                              float& resd)
{
  ASSERT(hullB != NULL);

  convex_polyhedron* hullA = this;
  float maxA = 0.0f, minA = 0.0f;
  float maxB = 0.0f, minB = 0.0f;
  convex_polyhedron::project(hullA, axis, posA, quatA, maxA, minA);
  convex_polyhedron::project(hullB, axis, posB, quatB, maxB, minB);

  if (maxA < minB || maxB < minA) {
    resd = 0.0f;
    return false;
  } // Separated

  float d0 = maxA - minB;
  float d1 = maxB - minA;

  resd = (d0 < d1) ? d0 : d1;
  return true;
}

float
convex_polyhedron::getPlaneConstantOfFace(_size facei)
{
  face_& f = faces[facei];
  math::vec3& n = faceNormals[facei];
  math::vec3& v = vertices[f.vertices[0]];
  return -n.dot(v);
}

inline bool
vertInsideFace(math::vec3* verts0,
               _size vlen,
               math::vec3& p0,
               float planeErr = 0.0f)
{
  // Work out the normal for the face
  math::vec3 v0 = verts0[1] - verts0[0];
  math::vec3 v1 = verts0[2] - verts0[0];
  math::vec3 n = v1.cross(v0).normal();
  // n = Normalize(n);

  for (int i = 0; i < vlen; i++) {
    math::vec3 s0 = verts0[i];
    math::vec3 s1 = verts0[(i + 1) % 4];
    math::vec3 sx = s0 + n * 10.0f;

    // Work out the normal for the face
    math::vec3 sv0 = s1 - s0;
    math::vec3 sv1 = sx - s0;
    math::vec3 sn = sv1.cross(sv0).normal();
    // sn = Normalize(sn);

    float d = s0.dot(sn);
    float d0 = p0.dot(sn) - d;

    // Outside the plane
    if (d0 > planeErr) {
      return false;
    }
  }
  return true;
}

#define CLIP_FACE_IMPL_CUSTOM
#undef CLIP_FACE_IMPL_CUSTOM

#ifdef CLIP_FACE_IMPL_CUSTOM
// Clip a face against a hull.
void
convex_polyhedron::clipFaceAgainstHull(const math::vec3& separatingNormal,
                                      const math::vec3& posA,
                                      const math::quat& quatA,
                                      structs::list<math::vec3>& worldVertsB1,
                                      float& minDist,
                                      float& maxDist,
                                      structs::list<contact_point_>& result)
{
  if (!vec3_is_finite(separatingNormal) ||
      separatingNormal.length2() < 1e-12f) {
    return;
  }
  static math::vec3 faceANormalWS = cVEC_ZERO, edge0 = cVEC_ZERO,
                    WorldEdge0 = cVEC_ZERO, worldPlaneAnormal1 = cVEC_ZERO,
                    planeNormalWS1 = cVEC_ZERO, worldA1 = cVEC_ZERO,
                    localPlaneNormal = cVEC_ZERO, planeNormalWS = cVEC_ZERO;

  convex_polyhedron* hullA = this;
  structs::list<math::vec3> worldVertsB2; //= [];

  structs::list<math::vec3>& pVtxIn = worldVertsB1;
  structs::list<math::vec3>& pVtxOut = worldVertsB2;

  // Find the face with normal closest to the separating axis
  _size closestFaceA = cNPOS;
  float dmin = cFLOAT_LARGEST;
  for (_size face = 0; face < hullA->faces.size(); face++) {
    faceANormalWS = hullA->faceNormals[face];
    faceANormalWS = quatA * faceANormalWS;
    // posA.vadd(faceANormalWS,faceANormalWS);
    float d = faceANormalWS.dot(separatingNormal);
    if (d < dmin) {
      dmin = d;
      closestFaceA = face;
    }
  }
  if (closestFaceA == cNPOS) {
    if (hullA->faces.size() == 0) {
      return;
    }
    closestFaceA = 0;
  } // did not find any closest face...

  // TODO: Optimize. Why do it at this stage???

  // Get the face and construct connected faces
  face_& polyA = hullA->faces[closestFaceA];
  polyA.nfacs = 0;
  for (_size i = 0; i < hullA->faces.size(); i++) {
    for (_size j = 0; j < hullA->faces[i].nverts; j++) {
      if (polyA.indexOfVert(hullA->faces[i].vertices[j]) !=
            cNPOS /* Sharing a vertex */
          &&
          i !=
            closestFaceA /* Not the one we are looking for connections from */
          && polyA.indexOfFace(i) == cNPOS /* Not already added */
      ) {
        polyA.faces[polyA.nfacs] = i;
        polyA.nfacs++;
      }
    }
  }
  // Clip the polygon to the back of the planes of all faces of hull A, that are
  // adjacent to the witness face
  _size numContacts = pVtxIn.size();
  _size numVerticesA = polyA.nverts;

  math::vec3 n = faceNormals[closestFaceA];

  static math::vec3 temp[50];
  int numVerts = 0;

  static math::vec3 temp_face[6];
  int tmpFaceLen = numVerticesA;

  for (int s_ = 0; s_ < numVerticesA; s_++) {
    temp_face[s_] = hullA->vertices[polyA.vertices[s_]];
  }

  for (int e0 = 0; e0 < numVerticesA; e0++) {
    math::vec3 s0 = hullA->vertices[polyA.vertices[e0]];
    math::vec3 s1 = hullA->vertices[polyA.vertices[(e0 + 1) % numVerticesA]];
    s0 = quatA * s0 + posA;
    s1 = quatA * s1 + posA;

    math::vec3 sx = s0 + quatA * n * 10.0f;

    // Work out the normal for the face
    math::vec3 sv0 = s1 - s0;
    math::vec3 sv1 = sx - s0;
    math::vec3 sn = sv1.cross(sv0).normal();
    // sn = Normalize(sn);
    float d = s0.dot(sn);

    for (int j = 0; j < pVtxIn.size(); j++) {
      math::vec3 p0 = pVtxIn[j];
      math::vec3 p1 =
        pVtxIn[(j + 1) %
               pVtxIn.size()]; // Loops back to the 0th for the last one

      float d0 = p0.dot(sn) - d;
      float d1 = p1.dot(sn) - d;

      // Check there on opposite sides of the plane
      if ((d0 * d1) < 0.0f) {
        math::vec3 pX = p0 + (p1 - p0) * (sn.dot(s0 - p0) / sn.dot(p1 - p0));

        if (vertInsideFace(temp_face, tmpFaceLen, pX, cEPS_E5)) {
          temp[numVerts] = pX;
          numVerts++;
        }
      }

      if (vertInsideFace(temp_face, tmpFaceLen, p0, cEPS_E5)) {
        temp[numVerts] = p0;
        numVerts++;
      }
    }
  }

  for (int i = 0; i < numVerts; i++) {
    for (int j = i; j < numVerts; j++) {
      if (i != j) {
        float dist = (temp[i] - temp[j]).length();

        if (dist < 0.01f) // what?
        {
          for (int k = j; k < numVerts; k++) {
            temp[k] = temp[k + 1];
          }
          numVerts--;
        }
      }
    }
  }

  // only keep contact points that are behind the witness face
  localPlaneNormal = faceNormals[closestFaceA];

  float localPlaneEq = getPlaneConstantOfFace(closestFaceA);
  planeNormalWS = localPlaneNormal;
  planeNormalWS = quatA * planeNormalWS;

  float planeEqWS = localPlaneEq - planeNormalWS.dot(posA);
  for (_size i = 0; i < numVerts; i++) {
    float depth = planeNormalWS.dot(temp[i]) + planeEqWS; //???
    if (depth <= minDist) {
      depth = minDist;
    }

    if (depth <= maxDist) {
      math::vec3& point = temp[i];
      if (depth <= 0.0) {
        result.push_back(contact_point_(point, planeNormalWS, depth));
        ::scene::visual::debug::draw_point(point, 10, cCOLOR_WHITE);
      }
    }
  }
}

#else

void
convex_polyhedron::clipFaceAgainstHull(const math::vec3& separatingNormal,
                                      const math::vec3& posA,
                                      const math::quat& quatA,
                                      structs::list<math::vec3>& worldVertsB1,
                                      float& minDist,
                                      float& maxDist,
                                      structs::list<contact_point_>& result)
{
  if (!vec3_is_finite(separatingNormal) ||
      separatingNormal.length2() < 1e-12f) {
    return;
  }
  static math::vec3 faceANormalWS = cVEC_ZERO, edge0 = cVEC_ZERO,
                    WorldEdge0 = cVEC_ZERO, worldPlaneAnormal1 = cVEC_ZERO,
                    planeNormalWS1 = cVEC_ZERO, worldA1 = cVEC_ZERO,
                    localPlaneNormal = cVEC_ZERO, planeNormalWS = cVEC_ZERO;

  convex_polyhedron* hullA = this;
  structs::list<math::vec3> worldVertsB2; //= [];

  structs::list<math::vec3>& pVtxIn = worldVertsB1;
  structs::list<math::vec3>& pVtxOut = worldVertsB2;

  // Find the face with normal closest to the separating axis
  _size closestFaceA = cNPOS;
  float dmin = cFLOAT_LARGEST;
  for (_size face = 0; face < hullA->faces.size(); face++) {
    faceANormalWS = hullA->faceNormals[face];
    faceANormalWS = quatA * faceANormalWS;
    // posA.vadd(faceANormalWS,faceANormalWS);
    float d = faceANormalWS.dot(separatingNormal);
    if (d < dmin) {
      dmin = d;
      closestFaceA = face;
    }
  }
  if (closestFaceA == cNPOS) {
    if (hullA->faces.size() == 0) {
      return;
    }
    closestFaceA = 0;
  } // did not find any closest face...

  face_& polyA = hullA->faces[closestFaceA];
  // TODO: Optimize. Why do it at this stage???
  /*
  //Get the face and construct connected faces

  polyA.nfacs= 0;
  for(_size i= 0; i< hullA->faces.size(); i++)
  {
    for(_size j= 0; j< hullA->faces[i].nverts; j++)
    {
      if(
           polyA.indexOfVert(hullA->faces[i].vertices[j])!= cNPOS /* Sharing a
  vertex/
        && i != closestFaceA /* Not the one we are looking for connections from
  /
        && polyA.indexOfFace(i)== cNPOS /* Not already added /
      )
      {
        polyA.faces[polyA.nfacs]= i;
        polyA.nfacs++;
      }
    }
  }
  */
  // Clip the polygon to the back of the planes of all faces of hull A, that are
  // adjacent to the witness face
  _size numContacts = pVtxIn.size();
  _size numVerticesA = polyA.nverts;

  for (int e0 = 0; e0 < numVerticesA; e0++) {
    math::vec3 a = hullA->vertices[polyA.vertices[e0]];
    math::vec3 b = hullA->vertices[polyA.vertices[(e0 + 1) % numVerticesA]];
    edge0 = a - b;
    WorldEdge0 = quatA * edge0; // + posA;

    worldPlaneAnormal1 = faceNormals
      [closestFaceA]; // transA.getBasis()*
                      // btVector3(polyA.m_plane[0],polyA.m_plane[1],polyA.m_plane[2]);
    worldPlaneAnormal1 = quatA * worldPlaneAnormal1;

    planeNormalWS1 = -WorldEdge0.cross(worldPlaneAnormal1);

    math::vec3 worldA1 = quatA * a + posA;
    float planeEqWS1 = -worldA1.dot(planeNormalWS1);

    math::vec3 planeNormalWS = planeNormalWS1;
    float planeEqWS = planeEqWS1;

    clipFaceAgainstPlane(pVtxIn, pVtxOut, planeNormalWS, planeEqWS);

    // Throw away all clipped points, but save the reamining until next clip
    pVtxIn.clear();
    for (int yi = 0; yi < pVtxOut.size(); yi++) {
      pVtxIn.push_back(pVtxOut[yi]);
    }
    pVtxOut.clear();
  }

  /*
  for (int i = 0; i < pVtxIn.size(); i++)
  {
    for (int j = i; j < pVtxIn.size(); j++)
    {
      if (i != j)
      {
        float dist = (pVtxIn[i] - pVtxIn[j]).length();

        if (dist < 0.05f)//what?
        {
          pVtxIn.removeAt(j);
        }
      }
    }
  }*/

  // only keep contact points that are behind the witness face
  localPlaneNormal = faceNormals[closestFaceA];

  float localPlaneEq = getPlaneConstantOfFace(closestFaceA);
  planeNormalWS = localPlaneNormal;
  planeNormalWS = quatA * planeNormalWS;

  float planeEqWS = localPlaneEq - planeNormalWS.dot(posA);
  for (_size i = 0; i < pVtxIn.size(); i++) {
    float depth = planeNormalWS.dot(pVtxIn[i]) + planeEqWS; //???
    if (depth <= minDist) {
      depth = minDist;
    }

    if (depth <= maxDist) {
      math::vec3& point = pVtxIn[i];
      if (depth < 1e-2) {
        result.push_back(contact_point_(point, planeNormalWS, depth));
#ifdef ENV_MODE_DEBUG
        ::scene::visual::debug::draw_point(point, 10, false, cCOLOR_WHITE);
#endif
      }
    }
  }
}
#endif
} // namespace physics

#undef CLIP_FACE_IMPL_CUSTOM