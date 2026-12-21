// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "./convexpoly.h"

namespace physics {

convex_polyhedron::convex_polyhedron(const math::vec3* apnts,
                                   _size npnts,
                                   const face_* afaces,
                                   _size nfaces,
                                   const math::vec3* aUnqAxes,
                                   _size naxis)
  : shape(shape::shape_type::CONVEXPOLYHEDRON)
  , vertices(apnts, npnts)
  , faces(afaces, nfaces)
  , uniqueAxes(aUnqAxes, naxis)
  , worldVerticesNeedsUpdate(true)
  , worldFaceNormalsNeedsUpdate(true)
{
  computeNormals();

  computeEdges();
  updateBoundingSphereRadius();
}

void
convex_polyhedron::calculateLocalInertia(float mass, math::vec3& target)
{
  // TODO: remove fucking target!!!
  static math::vec3 cli_aabbmin, cli_aabbmax;

  // Approximate with box inertia
  computeLocalAABB(cli_aabbmin, cli_aabbmax);
  float x = cli_aabbmax.x - cli_aabbmin.x, y = cli_aabbmax.y - cli_aabbmin.y,
        z = cli_aabbmax.z - cli_aabbmin.z;

  target.x = 1.0f / 12.0f * mass * (2 * y * 2 * y + 2 * z * 2 * z);
  target.y = 1.0f / 12.0f * mass * (2 * x * 2 * x + 2 * z * 2 * z);
  target.z = 1.0f / 12.0f * mass * (2 * y * 2 * y + 2 * x * 2 * x);
}

void
convex_polyhedron::updateBoundingSphereRadius()
{
  // Assume points are distributed with local (0,0,0) as center
  float max2 = 0.0f;
  for (int i = 0; i < vertices.size(); i++) {
    float norm2 = vertices[i].length2();
    if (norm2 > max2) {
      max2 = norm2;
    }
  }
  boundingSphereRadius = math::sqrtf(max2);
}

float
convex_polyhedron::volume()
{
  return 4.0f * cPI * boundingSphereRadius / 3.0f;
}

void
convex_polyhedron::computeLocalAABB(math::vec3& aabbmin, math::vec3& aabbmax)
{
  _size n = vertices.size();
  // static math::vec3 worldVert;

  aabbmin = math::vec3(cFLOAT_LARGEST, cFLOAT_LARGEST, cFLOAT_LARGEST);
  aabbmax = math::vec3(-cFLOAT_LARGEST, -cFLOAT_LARGEST, -cFLOAT_LARGEST);

  for (int i = 0; i < n; i++) {
    math::vec3& v = vertices[i];
    if (v.x < aabbmin.x) {
      aabbmin.x = v.x;
    } else if (v.x > aabbmax.x) {
      aabbmax.x = v.x;
    }
    if (v.y < aabbmin.y) {
      aabbmin.y = v.y;
    } else if (v.y > aabbmax.y) {
      aabbmax.y = v.y;
    }
    if (v.z < aabbmin.z) {
      aabbmin.z = v.z;
    } else if (v.z > aabbmax.z) {
      aabbmax.z = v.z;
    }
  }
}

void
convex_polyhedron::computeEdges()
{
  _size nv = vertices.size();
  structs::list<math::vec3>& edges = uniqueEdges;
  // edges.clear_size(); // edges.length = 0;

  static math::vec3 edge = cVEC_ZERO;

  for (int i = 0; i < faces.size(); i++) {
    physics::face_& face = faces[i];
    _size numVertices = face.nverts;

    for (int j = 0; j < numVertices; j++) {
      int k = (j + 1) % numVertices;
      edge = (vertices[face.vertices[j]] - vertices[face.vertices[k]]).normal();
      bool found = false;
      for (int p = 0; p < edges.size(); p++) {
        if (almostEquals(edges[p],
                         edge)) // || almostEquals(edges[p], edge)){ wtf???
        {
          found = true;
          break;
        }
      }

      if (!found) {
        edges.push_back(math::vec3(edge));
      }
    }
  }
}

// Compute the normals of the faces. Will reuse existing Vec3 objects in the
// .faceNormals array if they exist.
void
convex_polyhedron::computeNormals()
{
  faceNormals.clear();
  faceNormals.resize(faces.size());

  // Generate normals
  for (_size i = 0; i < faces.size(); i++) {
    // Check so all vertices exists for this face
    for (_size j = 0; j < faces[i].nverts; j++) {
      ASSERT(!(vertices[faces[i].vertices[j]] == cNPOS));
    }

    math::vec3& n = faceNormals[i];
    getFaceNormal(i, n);
    n = -n;
    // faceNormals[i] = n; ???
    math::vec3& vertex = vertices[faces[i].vertices[0]];
    if (n.dot(vertex) <= 0.0f) {
      mLOG_FATAL("Normal vector points toward shape!");
    }
  }
}

void
convex_polyhedron::getFaceNormal(const _size i, math::vec3& target)
{
  face_& f = faces[i];
  math::vec3& va = vertices[f.vertices[0]];
  math::vec3& vb = vertices[f.vertices[1]];
  math::vec3& vc = vertices[f.vertices[2]];
  convex_polyhedron::computeNormal(va, vb, vc, target);
}

// Get face normal given 3 vertices
void
convex_polyhedron::computeNormal(const math::vec3& va,
                                const math::vec3& vb,
                                const math::vec3& vc,
                                math::vec3& target)
{
  math::vec3 ab = vb - va;
  math::vec3 cb = vc - vb;

  target = cb.cross(ab);
  ASSERT(target.length2() > cEPS_E5);
  target = target.normal();
}

}

#include "./convexbody_impl1.h"
#include "./convexbody_impl2.h"