#include "./mesh.h"

#include <engine/rend/rend.h>

#include "../../../geom/boxes/obb.h"
#include "../../../geom/collisions/colliders/mesh_collider.h"
#include "../../armature/armature_ctl.h"
#include "../../scene.h"
#include "./meshinstance.h"

namespace scene {
namespace visual {

mesh::mesh(const structs::string& meshname)
  : ::scene::visual::drawable()
  , data::memstore_resource(meshname, data::res_type::RESTYPE_MESHES)
  //, m_drawCount(0)
  //, m_armature(NULL)
  , m_armature_ctl(NULL)
  , bake_collider(NULL)
  , m_vertex_array_object(rend::INVALID_VERTEX_LAYOUT)
{
}

bool
mesh::local_box(math::vec3& outMin, math::vec3& outMax)
{
  if (!m_bounds_valid) {
    const _size n = meshdata.positions.size();
    if (n == 0) {
      return false;
    }
    math::vec3 lo = meshdata.positions[0];
    math::vec3 hi = lo;
    for (_size i = 1; i < n; ++i) {
      const math::vec3& p = meshdata.positions[i];
      lo = math::vec3(math::fmin(lo.x, p.x), math::fmin(lo.y, p.y), math::fmin(lo.z, p.z));
      hi = math::vec3(math::fmax(hi.x, p.x), math::fmax(hi.y, p.y), math::fmax(hi.z, p.z));
    }
    m_bounds_min = lo;
    m_bounds_max = hi;
    m_bounds_valid = true;
  }
  outMin = m_bounds_min;
  outMax = m_bounds_max;
  return true;
}

bool
mesh::local_bounds(math::vec3& outCenter, float& outRadius)
{
  math::vec3 lo, hi;
  if (!local_box(lo, hi)) {
    return false;
  }
  outCenter = (lo + hi) * 0.5f;
  outRadius = (hi - lo).length() * 0.5f;
  return true;
}

void
mesh::forget_data()
{
  ASSERT(bake_collider == NULL && m_armature_ctl == NULL);
  m_forget_data = true;
  if (m_state != drawable::STATE_NULL) {
    let_go_of_data();
  }
}

void
mesh::let_go_of_data()
{
  math::vec3 lo, hi;
  local_box(lo, hi); // (worked out while they are there)
  meshdata.positions.clear();
  meshdata.normals.clear();
  meshdata.tangents.clear();
  meshdata.mat_indices.clear();
  meshdata.uvs.clear();
  meshdata.colors.clear();
}

mesh::mesh(const mesh& oth)
  : ::scene::visual::drawable()
  , data::memstore_resource(oth)
  , m_vertex_array_object(rend::INVALID_VERTEX_LAYOUT)
  , meshdata(oth.meshdata)
  , m_armature_ctl(oth.m_armature_ctl)
  , bake_collider(NULL)
{
  if (mDYN_CAST(geom::mesh_collider*, oth.bake_collider) != NULL) {
    use_mesh_collider(); // of its own data
  } else if (oth.bake_collider != NULL) {
    bake_collider = oth.bake_collider->clone();
  }
}

mesh::~mesh()
{
  // empty material ids ref
  if (bake_collider != NULL) {
    delete bake_collider;
    bake_collider = NULL;
  }
}

void
mesh::reinit()
{
  if (m_state != drawable::STATE_NULL)
    uninit();
  init();
}

void
mesh::vertices_changed()
{
  m_bounds_valid = false;
  ++m_shape_changes;
  if (m_state == drawable::STATE_NULL) {
    return;
  }
  rend::context_ifc* ctx = rend::context();
  const _size count = meshdata.num_vertices();
  const structs::list<math::vec3>* lists[3] = { &meshdata.positions, &meshdata.normals, &meshdata.tangents };
  const int buffers[3] = { mesh::POSITION_VB, mesh::NORMAL_VB, mesh::TANGENT_VB };
  for (int i = 0; i < 3; ++i) {
    ctx->bind_buffer(rend::buffer_target::BUFTARGET_VERTEX, m_vertex_buffer_objects[buffers[i]]);
    ctx->buffer_sub_data(rend::buffer_target::BUFTARGET_VERTEX, 0, count * sizeof(math::vec3), lists[i]->data());
  }
}

void
mesh::use_mesh_collider()
{
  bake_set_collider(
    new geom::mesh_collider(&meshdata.positions, &meshdata.mat_indices));
}

// (the objects that use the collider keep their pointer, so it stays the same
// one where it can)
void
mesh::reload_bake_collider_from(const ::scene::visual::mesh& src)
{
  geom::mesh_collider* own = mDYN_CAST(geom::mesh_collider*, bake_collider);
  if (own != NULL) {
    own->geometry_changed();
  }
  if (src.bake_collider == NULL) {
    return;
  }
  if (mDYN_CAST(geom::mesh_collider*, src.bake_collider) != NULL) {
    if (own == NULL) {
      use_mesh_collider();
    }
    return;
  }

  geom::obb* srcObb = mDYN_CAST(geom::obb*, src.bake_collider);
  geom::obb* dstObb = mDYN_CAST(geom::obb*, bake_collider);
  if (srcObb != NULL && dstObb != NULL) {
    dstObb->set_vertices(srcObb->vmin(), srcObb->vmax());
  } else if (srcObb != NULL) {
    bake_set_collider(new geom::obb(*srcObb));
  } else if (bake_collider == NULL) {
    bake_set_collider(src.bake_collider->clone());
  }
}

void
mesh::reload_geometry_from(const ::scene::visual::mesh& src)
{
  m_bounds_valid = false;
  ++m_shape_changes;

  meshdata = src.meshdata;
  m_material_index_offsets = src.m_material_index_offsets;
  reload_bake_collider_from(src);

  static_cast<data::memstore_resource*>(this)->is_stale = false;
  reinit();
}

const material_refs_list&
mesh::default_material_refs() const
{
  return meshdata.default_mat_refs;
}

drawable_type
mesh::get_drawable_type() const
{
  return m_armature_ctl != NULL ? drawable_type::DRAWTYPE_SKINNED_MESH
                                : drawable_type::DRAWTYPE_MESH;
}

void
mesh::uninit()
{
  ASSERT(m_state != drawable::STATE_NULL);

  rend::context_ifc* ctx = rend::context();
  if (ctx != NULL && m_vertex_array_object != rend::INVALID_VERTEX_LAYOUT) {
    ctx->delete_buffers(m_num_attributes, m_vertex_buffer_objects);
    m_num_attributes = 0;
    rend::VertexLayoutHandle layout = m_vertex_array_object;
    ctx->delete_vertex_layouts(1, &layout);
    m_vertex_array_object = rend::INVALID_VERTEX_LAYOUT;
  }

  drawable::uninit(); // sets the state to null
}

void
mesh::init()
{
  if (m_state != drawable::STATE_NULL)
    return;

  // vertex buffers
  m_num_attributes = attr_count::NUM_BUFFERS;

  bool hasArmature = m_armature_ctl != NULL;
  m_num_attributes =
    (hasArmature) ? attr_count::NUM_BUFFERS_ARMAT : attr_count::NUM_BUFFERS;
  const uint32 numVerts = meshdata.num_vertices();
  rend::context_ifc* ctx = rend::context();
  ASSERT(ctx != NULL);

  m_vertex_array_object = ctx->create_vertex_layout();
  ctx->bind_vertex_layout(m_vertex_array_object);

  m_vertex_buffer_objects[mesh::POSITION_VB] = ctx->create_buffer(
    rend::buffer_target::BUFTARGET_VERTEX,
    rend::buffer_usage::BUFUSAGE_STATIC,
    numVerts * sizeof(meshdata.positions[0]),
    meshdata.positions.data());
  ctx->bind_buffer(rend::buffer_target::BUFTARGET_VERTEX,
                   m_vertex_buffer_objects[mesh::POSITION_VB]);
  ctx->enable_vertex_attrib_array(mesh::POSITION_VB);
  ctx->vertex_attrib_pointer(
    0, 3, rend::attribute_type::ATTRTYPE_FLOAT, false, 0, 0);

  m_vertex_buffer_objects[mesh::TEXCOORD_VB] = ctx->create_buffer(
    rend::buffer_target::BUFTARGET_VERTEX,
    rend::buffer_usage::BUFUSAGE_STATIC,
    numVerts * sizeof(meshdata.uvs[0][0]),
    meshdata.uvs[0].data());
  ctx->bind_buffer(rend::buffer_target::BUFTARGET_VERTEX,
                   m_vertex_buffer_objects[mesh::TEXCOORD_VB]);
  ctx->enable_vertex_attrib_array(mesh::TEXCOORD_VB);
  ctx->vertex_attrib_pointer(
    1, 2, rend::attribute_type::ATTRTYPE_FLOAT, false, 0, 0);

  m_vertex_buffer_objects[mesh::NORMAL_VB] = ctx->create_buffer(
    rend::buffer_target::BUFTARGET_VERTEX,
    rend::buffer_usage::BUFUSAGE_STATIC,
    numVerts * sizeof(meshdata.normals[0]),
    meshdata.normals.data());
  ctx->bind_buffer(rend::buffer_target::BUFTARGET_VERTEX,
                   m_vertex_buffer_objects[mesh::NORMAL_VB]);
  ctx->enable_vertex_attrib_array(mesh::NORMAL_VB);
  ctx->vertex_attrib_pointer(
    2, 3, rend::attribute_type::ATTRTYPE_FLOAT, false, 0, 0);

  m_vertex_buffer_objects[mesh::TANGENT_VB] = ctx->create_buffer(
    rend::buffer_target::BUFTARGET_VERTEX,
    rend::buffer_usage::BUFUSAGE_STATIC,
    numVerts * sizeof(meshdata.tangents[0]),
    meshdata.tangents.data());
  ctx->bind_buffer(rend::buffer_target::BUFTARGET_VERTEX,
                   m_vertex_buffer_objects[mesh::TANGENT_VB]);
  ctx->enable_vertex_attrib_array(mesh::TANGENT_VB);
  ctx->vertex_attrib_pointer(
    3, 3, rend::attribute_type::ATTRTYPE_FLOAT, false, 0, 0);

  if (hasArmature) {
    m_vertex_buffer_objects[mesh::JOINT_INDICES_VB] = ctx->create_buffer(
      rend::buffer_target::BUFTARGET_VERTEX,
      rend::buffer_usage::BUFUSAGE_STATIC,
      numVerts * sizeof(m_armature_ctl->skin_vertex_assoc[0]),
      m_armature_ctl->skin_vertex_assoc.data());
    ctx->bind_buffer(rend::buffer_target::BUFTARGET_VERTEX,
                     m_vertex_buffer_objects[mesh::JOINT_INDICES_VB]);
    ctx->enable_vertex_attrib_array(mesh::JOINT_INDICES_VB);
    ctx->vertex_attrib_pointer(
      4, 3, rend::attribute_type::ATTRTYPE_FLOAT, false, 0, 0);

    m_vertex_buffer_objects[mesh::JOINT_WEIGHTS_VB] = ctx->create_buffer(
      rend::buffer_target::BUFTARGET_VERTEX,
      rend::buffer_usage::BUFUSAGE_STATIC,
      numVerts * sizeof(m_armature_ctl->skin_vertex_weights[0]),
      m_armature_ctl->skin_vertex_weights.data());
    ctx->bind_buffer(rend::buffer_target::BUFTARGET_VERTEX,
                     m_vertex_buffer_objects[mesh::JOINT_WEIGHTS_VB]);
    ctx->enable_vertex_attrib_array(mesh::JOINT_WEIGHTS_VB);
    ctx->vertex_attrib_pointer(
      5, 3, rend::attribute_type::ATTRTYPE_FLOAT, false, 0, 0);
  }

  m_vertex_buffer_objects[m_num_attributes - 1] =
    ctx->create_buffer(rend::buffer_target::BUFTARGET_INDEX, rend::buffer_usage::BUFUSAGE_STATIC, 0, NULL);
  ctx->bind_buffer(rend::buffer_target::BUFTARGET_INDEX,
                   m_vertex_buffer_objects[m_num_attributes - 1]);
  m_material_index_offsets.clear();

  _size totBuffSize_ = 0;
  for (int mi = 0; mi < meshdata.mat_indices.size(); mi++) {
    structs::list<uint32>& matIndicesObj = meshdata.mat_indices[mi];
    totBuffSize_ += matIndicesObj.size();
  }
  ASSERT(totBuffSize_ > 0);
  ctx->buffer_data(rend::buffer_target::BUFTARGET_INDEX,
                   totBuffSize_ * sizeof(uint32),
                   NULL,
                   rend::buffer_usage::BUFUSAGE_STATIC);

  _size last_Offset = 0;
  for (int mi = 0; mi < meshdata.mat_indices.size(); mi++) {
    structs::list<uint32>& matIndicesObj = meshdata.mat_indices[mi];
    m_material_index_offsets.push_back(
      structs::pair<_size, _size>(last_Offset, matIndicesObj.size()));
    ctx->buffer_sub_data(rend::buffer_target::BUFTARGET_INDEX,
                         last_Offset * sizeof(uint32),
                         matIndicesObj.size() * sizeof(uint32),
                         &matIndicesObj.data()[0]);

    last_Offset += matIndicesObj.size();
  }

  ctx->bind_vertex_layout(0);

  drawable::init(); // sets the state to ready

  if (m_forget_data) {
    let_go_of_data();
  }

  // if(m_isInstanced) { init_instanced(); }
}

void
mesh::bind()
{
  if (m_state == drawable::STATE_BOUND)
    return;

  if (m_state == drawable::STATE_NULL) {
    init();
  }
  ASSERT(m_state == drawable::STATE_READY);
  rend::context()->bind_vertex_layout(m_vertex_array_object);
  drawable::bind();
  report_usage();
}

void
mesh::render_instanced(uint32 matindex, _size num_instances)
{
  // draw instanced
  const structs::pair<_size, _size>& matIndicesObj =
    m_material_index_offsets[matindex];
  rend::context()->draw_elements_instanced(
    rend::primitive_type::PRIM_TRIANGLES,
    (int32)matIndicesObj.second,
    rend::index_type::INDEXTYPE_UINT32,
    (void*)(matIndicesObj.first * sizeof(uint32)),
    (int32)num_instances);
}

void
mesh::render(uint32 matindex)
{
  const structs::pair<_size, _size>& matIndicesObj =
    m_material_index_offsets[matindex];
  rend::context()->draw_elements(
    rend::primitive_type::PRIM_TRIANGLES,
    (int32)matIndicesObj.second,
    rend::index_type::INDEXTYPE_UINT32,
    (void*)(matIndicesObj.first * sizeof(uint32)));
}

void
mesh::unbind()
{
  if (m_state == drawable::STATE_READY)
    return;
  // destroy buffers
  // ASSERT(m_state != drawable::STATE_READY)

  rend::context()->bind_vertex_layout(0);
  drawable::unbind(); // sets the state to ready
}

void
mesh::set_armature_ctl(::scene::armature_ctl* ctl)
{
  m_armature_ctl = ctl;

  if (m_state != drawable::STATE_NULL) {
    reinit();
  }
}

} // namespace visual
} // namespace scene