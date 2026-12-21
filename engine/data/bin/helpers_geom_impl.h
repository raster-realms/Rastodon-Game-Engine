#include <GL/glew.h>
#include <engine/rend/gl_constants.h>

#include "../memstore/memstore_resource.h"
#include "./helpers.h"

namespace data {

// unit specific
bool
bin_read_meshdata_source(res::stream* binstream,
                          ::scene::visual::mesh_data& meshdata);
static void
bin_skip_numbers(res::stream* binstream, _size count)
{
  for (_size i = 0; i < count; ++i) {
    uint32 skipped;
    bin_read_number<uint32>(binstream, &skipped, 1);
  }
}

bool
bin_read_mesh_geom(
  res::stream* binstream,
  structs::hashmap<structs::string, ::scene::visual::mesh*>& meshes,
  data::bin* bin)
{
  // read mesh name
  structs::string meshName;
  bin_read_string(binstream, meshName);

  structs::string meshId;
  bin_read_string(binstream, meshId);

  // create mesh instance
  // ASSERT(data::bin::loadArgs != NULL);

  // ASSERT(false);//mesh name or mesh id to constr
  ::scene::visual::mesh* meshInst = new ::scene::visual::mesh(
    meshName); // data::bin::loadArgs->constructMesh(meshName, meshId);

  // set bin and memstore refs
  meshInst->binref = bin;
  meshInst->storeref = bin->store;

  // set collider
  meshInst->use_mesh_collider();

  // ::scene::visual::mesh* mesh =
  // space_game::tile_mesh* mesh = new space_game::tile_mesh();

  ASSERT(meshInst != NULL);

  // meshInst->name= meshName;
  // meshInst->id= meshId;
  meshes.set(meshName, meshInst);

  // read primitive type
  uint32 primNum = -1;
  bin_read_number<uint32>(binstream, &primNum, 1);

  // We don't like them nontriangular meshes here!
  if ((uint32)primNum !=
      (uint32)::scene::visual::primitives_type::PRIMIT_TRIANGLES) {
    return false;
  }

  // read number of sources
  uint32 nsrc = 0;
  bin_read_number<uint32>(binstream, &nsrc, 1);

  // read number of inputs
  uint32 ninp = 0;
  bin_read_number<uint32>(binstream, &ninp, 1);

  // read input semantics
  meshInst->meshdata.input_semantics.reserve(ninp);

  // read inputs semantic map
  for (uint32 si = 0; si < ninp; si++) {
    uint32 sem_ = 0;
    bin_read_number<uint32>(binstream, &sem_, 1);
    meshInst->meshdata.input_semantics.push_back(sem_);
  }

  // read mesh geom sources
  for (uint32 si = 0; si < nsrc; si++) {
    if (!bin_read_meshdata_source(binstream, meshInst->meshdata)) {
      return false;
    }
  }
  // read indices by material

  // read number of materials
  uint32 numMats = 0;
  bin_read_number<uint32>(binstream, &numMats, 1);

  // read material indices
  for (uint32 matti = 0; matti < numMats; matti++) {
    // read material id
    uint32 ind_ = 0;
    bin_read_number<uint32>(binstream, &ind_, 1);
    int storeMatId =
      bin->binToMemstoreMatLookup[ind_].store_mat_id; // global mat id

    // insert material object
    meshInst->meshdata.default_mat_refs.push_back(
      data::material_ref(bin->store, storeMatId));
    structs::list<uint32>* matObj = meshInst->meshdata.mat_indices.push_back(
      structs::list<uint32>()); // meshInst->meshdata.mat_indices[matti];

    // TODO: Add material slots, parallel to the material refs.

    uint32 numMatInd = 0;
    bin_read_number<uint32>(binstream, &numMatInd, 1);

    // read indices array

    // meshInst->meshData.indices.reserve(numInd);
    matObj->reserve(numMatInd);
    for (uint32 ii = 0; ii < numMatInd; ii++) {
      uint32 ind_ = 0;
      bin_read_number<uint32>(binstream, &ind_, 1);
      matObj->push_back(ind_);
    }
  }

  // ensure uvs
  if (meshInst->meshdata.uvs.size() == 0) {
    structs::list<math::vec2> defaultUVs_;
    for (int ui = 0; ui < meshInst->meshdata.positions.size(); ui++) {
      defaultUVs_.push_back(math::vec2(0.0f, 0.0f));
    }
    meshInst->meshdata.uvs.push_back(defaultUVs_);
  }

  // A position id for every vertex, then the edges with two indices and the
  // triangles with six: they repeat the indices above (geom::mesh_topology
  // makes the edges for whoever needs them).
  bin_skip_numbers(binstream, meshInst->meshdata.positions.size());
  for (int numbers = 2; numbers <= 6; numbers += 4) {
    uint32 count = 0;
    bin_read_number<uint32>(binstream, &count, 1);
    bin_skip_numbers(binstream, (_size)count * numbers);
  }

  meshInst->meshdata.make_tangents();

  return true; // read successfull
}

// impl
bool
bin_read_meshdata_source(res::stream* binstream,
                          ::scene::visual::mesh_data& meshdata)
{
  uint32 semanticNum = -1, numEl = 0, stride = 1;
  uint32 glType = rend::consts::FLOAT;
  bin_read_number<uint32>(binstream, &semanticNum, 1);
  bin_read_number<uint32>(binstream, &glType, 1);
  bin_read_number<uint32>(binstream, &numEl, 1);
  bin_read_number<uint32>(binstream, &stride, 1);

  if (numEl == 0)
    return false;

  // determine semantic type
  ::scene::visual::semantic_type semantic =
    ::scene::visual::semantic_type(semanticNum);

  uint32 unitSize = (glType == rend::consts::FLOAT) ? sizeof(float)
                    : (glType == rend::consts::INT) ? sizeof(int)
                                         : 1;
  uint32 unitCount = numEl / stride;

  if (stride == 4) // read vec4 source
  {
    if (semantic == ::scene::visual::semantic_type::SEMANT_COLOR) {
      structs::list<math::vec4>* targVertListT =
        meshdata.colors.push_back(structs::list<math::vec4>());

      // read source
      targVertListT->reserve(unitCount);
      for (uint32 vi = 0; vi < unitCount; vi++) {
        math::vec4 rv_;
        binstream->read_raw(&rv_.x, unitSize);
        binstream->read_raw(&rv_.y, unitSize);
        binstream->read_raw(&rv_.z, unitSize);
        binstream->read_raw(&rv_.w, unitSize);
        targVertListT->push_back(rv_);
      }

      return true;
    }
    return false;
  } else if (stride == 3) // read vec3 source
  {
    structs::list<math::vec3>* targVertList = NULL;
    if (semantic == ::scene::visual::semantic_type::SEMANT_POSITION) {
      targVertList = &meshdata.positions;
    } else if (semantic == ::scene::visual::semantic_type::SEMANT_NORMAL) {
      targVertList = &meshdata.normals;
    } else if (semantic == ::scene::visual::semantic_type::SEMANT_COLOR) {
      // special case: Because the colors can have/(have not) an alpha component
      // written in the bin! The other case is for stride =4
      structs::list<math::vec4>* targVertListT =
        meshdata.colors.push_back(structs::list<math::vec4>());

      // read source
      targVertListT->reserve(unitCount);
      for (uint32 vi = 0; vi < unitCount; vi++) {
        math::vec4 rv_;
        binstream->read_raw(&rv_.x, unitSize);
        binstream->read_raw(&rv_.y, unitSize);
        binstream->read_raw(&rv_.z, unitSize);
        rv_.w = 1.0f; // for 3-stride, the alpha is 1.0
        targVertListT->push_back(rv_);
      }

      return true;
    }

    ASSERT(targVertList != NULL);
    if (targVertList == NULL)
      return false;

    // read source
    targVertList->reserve(unitCount);
    for (uint32 vi = 0; vi < unitCount; vi++) {
      math::vec3 rv_;
      binstream->read_raw(&rv_.x, unitSize);
      binstream->read_raw(&rv_.y, unitSize);
      binstream->read_raw(&rv_.z, unitSize);

      targVertList->push_back(rv_);
    }

    return true;
  } else if (stride == 2) {
    structs::list<math::vec2>* targVertList = NULL;
    if (semantic == ::scene::visual::semantic_type::SEMANT_UV) {
      targVertList = meshdata.uvs.push_back(structs::list<math::vec2>());
    }

    ASSERT(targVertList != NULL);
    if (targVertList == NULL)
      return false;

    // read source
    targVertList->reserve(unitCount);
    for (uint32 vi = 0; vi < unitCount; vi++) {
      math::vec2 rv_;
      binstream->read_raw(&rv_.x, unitSize);
      binstream->read_raw(&rv_.y, unitSize);
      targVertList->push_back(rv_);
    }

    return true;
  }

  return false;
}

} // namespace data
