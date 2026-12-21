// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "./convexpoly.h"

namespace physics {

  void convex_polyhedron::clipFaceAgainstPlane(
      structs::list<math::vec3>& inVertices
    , structs::list<math::vec3>& outVertices
    , const math::vec3& planeNormal
    , const float planeConstant
  )
  {
    static float n_dot_first= 0.0f, n_dot_last= 0.0f;
    _size numVerts = inVertices.size();

    if(numVerts < 2) { return; } // outVertices;

    math::vec3 firstVertex= inVertices[numVerts-1];
    math::vec3 lastVertex= inVertices[0];

    n_dot_first= planeNormal.dot(firstVertex) + planeConstant;

    for(int vi= 0; vi< numVerts; vi++)
    {
      lastVertex = inVertices[vi];
      n_dot_last = planeNormal.dot(lastVertex) + planeConstant;
      if(n_dot_first < 0.0)
      {
        if(n_dot_last < 0.0)
        {
          //Start < 0, end < 0, so output lastVertex
          math::vec3 newv= lastVertex;
          outVertices.push_back(newv);
        }
        else
        {
          //Start < 0, end >= 0, so output intersection
          math::vec3 newv= firstVertex.lerp(lastVertex, n_dot_first/(n_dot_first-n_dot_last));
          outVertices.push_back(newv);
        }
      }
      else
      {
        if(n_dot_last< 0.0)
        {
          //Start >= 0, end < 0 so output intersection and end
          math::vec3 newv= firstVertex.lerp(lastVertex, n_dot_first/(n_dot_first-n_dot_last));
          outVertices.push_back(newv);
          outVertices.push_back(lastVertex);
        }
      }
      firstVertex = lastVertex;
      n_dot_first = n_dot_last;
    }
    //return outVertices;
  }

  //Updates .worldVertices and sets .worldVerticesNeedsUpdate to false.
  void convex_polyhedron::computeWorldVertices(const math::vec3& apos, const math::quat& aquat)
  {
    _size N = vertices.size();
    while(worldVertices.size() < N) { worldVertices.push_back(cVEC_ZERO); }

    for(int i=0; i< N; i++)
    {
      worldVertices[i]= aquat*vertices[i];
      worldVertices[i]= apos + worldVertices[i];
    }

    worldVerticesNeedsUpdate = false;
  }

  void convex_polyhedron::computeWorldFaceNormals(const math::quat& aquat)
  {
    int N = faceNormals.size();
    while(worldFaceNormals.size() < N) { worldFaceNormals.push_back(cVEC_ZERO); }

    //math::vec3 normals= faceNormals, worldNormals= worldFaceNormals;
    for(int i= 0; i< N; i++) {
      worldFaceNormals[i]= aquat*faceNormals[i];
    }

    worldFaceNormalsNeedsUpdate = false;
  }

  void convex_polyhedron::calculateWorldAABB(
      const math::vec3& apos, const math::quat& aquat
    , math::vec3& min, math::vec3& max
  )
  {
    static math::vec3 v = cVEC_ZERO;
    _size n = vertices.size(); //var minx,miny,minz,maxx,maxy,maxz;

    math::vec3 _min= math::vec3(cFLOAT_LARGEST, cFLOAT_LARGEST, cFLOAT_LARGEST);
    math::vec3 _max= math::vec3(-cFLOAT_LARGEST, -cFLOAT_LARGEST, -cFLOAT_LARGEST);

    for(_size i= 0; i< n; i++)
    {
      v= vertices[i];
      v= aquat*v;
      v= apos + v;

      if(v.x< _min.x) { _min.x = v.x; }
      else if(v.x> _max.x) { _max.x = v.x; }

      if(v.y< _min.y) { _min.y = v.y; }
      else if(v.y> _max.y) { _max.y = v.y; }

      if(v.z< _min.z) { _min.z = v.z; }
      else if(v.z> _max.z) { _max.z = v.z; }
    }
    min= _min;//.set(minx,miny,minz);
    max= _max;//.set(maxx,maxy,maxz);
  }

  math::vec3 convex_polyhedron::getAveragePointLocal()
  {
    math::vec3 targ_= cVEC_ZERO;
    _size n = vertices.size();
    for(_size i= 0; i< n; i++) { targ_= targ_ + vertices[i]; }
    targ_= targ_*1.0f/(float)n;
    return targ_;
  }

  void convex_polyhedron::transformAllPoints(math::vec3* aoffs, math::quat* aquat)
  {
    _size n = vertices.size();

    //Apply rotation
    if(aquat != NULL)
    {
      //Rotate vertices
      math::quat& qq_= *aquat;
      for(_size i= 0; i< n; i++) { math::vec3& v= vertices[i]; v= qq_*v; }
      
      //Rotate face normals
      for(_size i= 0; i< faceNormals.size(); i++) { math::vec3& v= faceNormals[i]; v= qq_*v; }
      /* why not???
      // Rotate edges
      for(var i=0; i<this.uniqueEdges.length; i++){
          var v = this.uniqueEdges[i];
          quat.vmult(v,v);
      }*/
    }

    //Apply offset
    if(aoffs != NULL)
    {
      math::vec3& pp_= *aoffs;
      for(_size i= 0; i< n; i++) { math::vec3& v = vertices[i]; v= v + pp_; }
    }
  }

  //Checks whether p is inside the polyhedra. Must be in local coords. The point lies outside of the convex hull of the other points if and only if the direction of all the vectors from it to those other points are on less than one half of a sphere around it.
  bool convex_polyhedron::pointIsInside(const math::vec3& p)//p is in local frame
  {
    static math::vec3 pointInside = cVEC_ZERO;
    static math::vec3 vToP = cVEC_ZERO;
    static math::vec3 vToPointInside = cVEC_ZERO;

    _size n = vertices.size();
    _size N = faces.size();

    pointInside= getAveragePointLocal();

    for(_size i= 0; i< N; i++)
    {
      _size numVertices = faces[i].nverts;
      math::vec3& n = faceNormals[i];
      math::vec3& v = vertices[faces[i].vertices[0]];//We only need one point in the face

      //This dot product determines which side of the edge the point is
      vToP= p-v;
      float r1= n.dot(vToP);

      vToPointInside= pointInside-v;
      float r2= n.dot(vToPointInside);

      if((r1<0 && r2>0) || (r1>0 && r2<0)) { return false; } //Encountered some other sign. Exit.
    }
    //If we got here, all dot products were of the same sign.
    return true;
  }

  //Get max and min dot product of a convex hull at position (pos,quat) projected onto an axis. Results are saved in the array maxmin.
  void convex_polyhedron::project(
      convex_polyhedron* hull, const math::vec3& axis
    , const math::vec3& apos, const math::quat& aquat
    , float& resmax, float& resmin
  )
  {
    ASSERT(hull != NULL);
    static math::vec3 worldVertex= cVEC_ZERO;
    static math::vec3 localAxis= cVEC_ZERO;
    static math::vec3 localOrigin= cVEC_ZERO;

    float max= 0.0f, min= 0.0f;
    _size n = hull->vertices.size();
    structs::list<math::vec3>& vs= hull->vertices;

    localOrigin= cVEC_ZERO;

    //transform the axis to locals
    localAxis= transform::vectorToLocalFrame(apos, aquat, axis);
    localOrigin= transform::pointToLocalFrame(apos, aquat, localOrigin);

    float add = localOrigin.dot(localAxis);
    min = max = vs[0].dot(localAxis);

    for(_size i= 1; i< n; i++)
    {
      float val = vs[i].dot(localAxis);

      if(val > max) { max = val; }
      if(val < min) { min = val; }
    }

    min -= add; max -= add;
    if(min> max) { float temp = min; min = max; max = temp; } //Inconsistent - swap

    //Output
    resmax = max; resmin = min;
  }

}