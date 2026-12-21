#include "./m3d_loader.h"

#define M3D_IMPLEMENTATION
#define M3D_LOG(x)
#include <engine/3rdparty/m3d/m3d.h>

#include <engine/game/game.h>
#include <engine/platf.h>
#include <engine/scene/animations/animation.h>
#include <engine/scene/visual/core/material.h>

#include <stdio.h>
#include <string.h>

namespace data {
namespace m3d_loader {

namespace {

static char s_m3d_base_dir[512] = {};
static const load_options* s_active_load_options = NULL;

static math::vec3
apply_up_axis_fix(const math::vec3& v)
{
  if (s_active_load_options == NULL || !s_active_load_options->fix_up_axis) {
    return v;
  }
  return math::vec3(v.x, -v.z, v.y);
}

static math::mat4
apply_up_axis_fix(const math::mat4& m)
{
  if (s_active_load_options == NULL || !s_active_load_options->fix_up_axis) {
    return m;
  }

  math::mat4 r;
  r.identity();
  r.e11 = 0.0f;
  r.e12 = -1.0f;
  r.e21 = 1.0f;
  r.e22 = 0.0f;
  return r * m * r.transpose();
}

static math::vec3
apply_import_axis_flip(const math::vec3& v)
{
  return apply_up_axis_fix(v);
}

static math::mat4
apply_import_axis_flip(const math::mat4& m)
{
  return apply_up_axis_fix(m);
}

struct load_options_scope
{
  explicit load_options_scope(const load_options& opts)
    : active(&opts)
  {
    s_active_load_options = active;
  }

  ~load_options_scope() { s_active_load_options = NULL; }

private:
  const load_options* active;
};

static void
set_m3d_base_dir(const char* filepath)
{
  s_m3d_base_dir[0] = '\0';
  if (filepath == NULL || filepath[0] == '\0') {
    return;
  }

  const char* lastSlash = filepath;
  for (const char* p = filepath; *p != '\0'; ++p) {
    if (*p == '\\' || *p == '/') {
      lastSlash = p;
    }
  }

  if (lastSlash == filepath) {
    return;
  }

  const size_t len = (size_t)(lastSlash - filepath);
  if (len >= sizeof(s_m3d_base_dir)) {
    return;
  }

  memcpy(s_m3d_base_dir, filepath, len);
  s_m3d_base_dir[len] = '\0';
}

static bool
read_file_bytes(const char* path, unsigned char** out, unsigned int* out_size)
{
  if (path == NULL || out == NULL || out_size == NULL) {
    return false;
  }

  *out = NULL;
  *out_size = 0;

  FILE* file = fopen(path, "rb");
  if (file == NULL) {
    return false;
  }

  if (fseek(file, 0, SEEK_END) != 0) {
    fclose(file);
    return false;
  }

  const long fileSize = ftell(file);
  if (fileSize <= 0) {
    fclose(file);
    return false;
  }

  if (fseek(file, 0, SEEK_SET) != 0) {
    fclose(file);
    return false;
  }

  unsigned char* buffer =
    (unsigned char*)M3D_MALLOC((size_t)fileSize + 1u);
  if (buffer == NULL) {
    fclose(file);
    return false;
  }

  const size_t readBytes = fread(buffer, 1, (size_t)fileSize, file);
  fclose(file);
  if (readBytes != (size_t)fileSize) {
    M3D_FREE(buffer);
    return false;
  }

  buffer[fileSize] = 0;
  *out = buffer;
  *out_size = (unsigned int)fileSize;
  return true;
}

static bool
path_has_extension(const char* path, const char* ext)
{
  if (path == NULL || ext == NULL) {
    return false;
  }

  const char* dot = strrchr(path, '.');
  if (dot == NULL) {
    return false;
  }

  const char* extStart = dot + 1;
  for (int i = 0; ext[i] != '\0'; ++i) {
    char a = extStart[i];
    char b = ext[i];
    if (a >= 'A' && a <= 'Z') {
      a = (char)(a - 'A' + 'a');
    }
    if (b >= 'A' && b <= 'Z') {
      b = (char)(b - 'A' + 'a');
    }
    if (a != b) {
      return false;
    }
  }

  return true;
}

static unsigned char*
try_read_texture_file(const char* filename, unsigned int* size)
{
  unsigned char* buffer = NULL;
  if (read_file_bytes(filename, &buffer, size)) {
    return buffer;
  }

  if (s_m3d_base_dir[0] == '\0') {
    return NULL;
  }

  char path[512] = {};
  snprintf(path, sizeof(path), "%s/%s", s_m3d_base_dir, filename);
  if (read_file_bytes(path, &buffer, size)) {
    return buffer;
  }

  if (!path_has_extension(filename, ".png")) {
    snprintf(path, sizeof(path), "%s/%s.png", s_m3d_base_dir, filename);
    if (read_file_bytes(path, &buffer, size)) {
      return buffer;
    }
  }

  const char* baseName = strrchr(filename, '\\');
  if (baseName == NULL) {
    baseName = strrchr(filename, '/');
  }
  if (baseName != NULL) {
    baseName++;
    snprintf(path, sizeof(path), "%s/%s", s_m3d_base_dir, baseName);
    if (read_file_bytes(path, &buffer, size)) {
      return buffer;
    }
    if (!path_has_extension(baseName, ".png")) {
      snprintf(path, sizeof(path), "%s/%s.png", s_m3d_base_dir, baseName);
      if (read_file_bytes(path, &buffer, size)) {
        return buffer;
      }
    }
  }

  return NULL;
}

static math::mat4
mat4_from_m3d_cols(const M3D_FLOAT* m)
{
  math::mat4 out;
  memcpy(&out.e00, m, sizeof(float) * 16);
  return apply_import_axis_flip(out.transpose());
}

static math::mat4
bone_local_matrix(m3d_t* model, const m3dtr_t& bonePose)
{
  if (bonePose.pos >= model->numvertex || bonePose.ori >= model->numvertex) {
    math::mat4 id;
    id.identity();
    return id;
  }
  M3D_FLOAT m[16];
  _m3d_mat(m, &model->vertex[bonePose.pos], &model->vertex[bonePose.ori]);
  return mat4_from_m3d_cols(m);
}

static math::vec3
m3d_vertex_position(m3d_t* model, M3D_INDEX idx)
{
  if (idx >= model->numvertex) {
    return math::vec3(0.0f, 0.0f, 0.0f);
  }
  const m3dv_t& v = model->vertex[idx];
  return apply_import_axis_flip(math::vec3(v.x, v.y, v.z));
}

static math::vec3
m3d_vertex_normal(m3d_t* model, M3D_INDEX idx)
{
  if (idx >= model->numvertex) {
    return math::vec3(0.0f, 0.0f, 1.0f);
  }
  const m3dv_t& v = model->vertex[idx];
  math::vec3 n(v.x, v.y, v.z);
  if (n.length2() < 1e-8f) {
    return math::vec3(0.0f, 0.0f, 1.0f);
  }
  return apply_import_axis_flip(n.normal());
}

static math::vec2
m3d_face_uv(m3d_t* model, M3D_INDEX tidx)
{
  if (tidx >= model->numtmap) {
    return math::vec2(0.0f, 0.0f);
  }
  return math::vec2(model->tmap[tidx].u, model->tmap[tidx].v);
}

static void
pack_skin_weights(const m3ds_t& skin,
                  math::vec3& outAssoc,
                  math::vec3& outWeights)
{
  float weights[M3D_NUMBONE];
  int bones[M3D_NUMBONE];
  int count = 0;
  float total = 0.0f;

  for (int wi = 0; wi < M3D_NUMBONE; ++wi) {
    if (skin.boneid[wi] == M3D_UNDEF || skin.weight[wi] <= 0.0f) {
      continue;
    }
    bones[count] = (int)skin.boneid[wi];
    weights[count] = skin.weight[wi];
    total += weights[count];
    count += 1;
  }

  if (count == 0) {
    outAssoc = math::vec3(0.0f, 0.0f, 0.0f);
    outWeights = math::vec3(1.0f, 0.0f, 0.0f);
    return;
  }

  for (int wi = 0; wi < count; ++wi) {
    weights[wi] /= total;
  }

  outAssoc.x = (float)bones[0];
  outAssoc.y = count > 1 ? (float)bones[1] : (float)bones[0];
  outAssoc.z = count > 2 ? (float)bones[2] : (float)bones[0];
  outWeights.x = weights[0];
  outWeights.y = count > 1 ? weights[1] : 0.0f;
  outWeights.z = count > 2 ? weights[2] : 0.0f;
}

static void
build_bone_world_mats(m3d_t* model,
                      ::scene::armature_ctl* armature,
                      m3dtr_t* skeleton,
                      structs::list<math::mat4>& outWorldMats)
{
  outWorldMats.clear();
  outWorldMats.resize(model->numbone, math::cMAT4_IDENTITY);

  structs::list<uint8> resolved;
  resolved.resize(model->numbone, 0);

  bool progress = true;
  int guard = 0;
  while (progress && guard++ < (int)model->numbone + 2) {
    progress = false;
    for (M3D_INDEX bi = 0; bi < model->numbone; ++bi) {
      if (resolved[bi]) {
        continue;
      }

      const math::mat4 localMat = bone_local_matrix(model, skeleton[bi]);
      const uint32 parent = armature->joints[bi].parent_joint_index;
      if (parent == cNPOS32 || parent >= (uint32)model->numbone) {
        outWorldMats[bi] = localMat;
        resolved[bi] = 1;
        progress = true;
      } else if (resolved[parent]) {
        outWorldMats[bi] = outWorldMats[parent] * localMat;
        resolved[bi] = 1;
        progress = true;
      }
    }
  }

  for (M3D_INDEX bi = 0; bi < model->numbone; ++bi) {
    if (!resolved[bi]) {
      outWorldMats[bi] = bone_local_matrix(model, skeleton[bi]);
    }
  }
}

static unsigned char*
m3d_read_file_cb(char* filename, unsigned int* size)
{
  if (filename == NULL || size == NULL) {
    return NULL;
  }

  unsigned char* buffer = try_read_texture_file(filename, size);
  if (buffer != NULL) {
    return buffer;
  }

  return NULL;
}

static void
m3d_free_file_cb(void* buffer)
{
  M3D_FREE(buffer);
}

static void
release_loaded_file_buffer(m3d_t* model, unsigned char* file_data)
{
  if (file_data == NULL) {
    return;
  }
  if (model != NULL && (model->flags & M3D_FLG_FREERAW) != 0) {
    return;
  }
  m3d_free_file_cb(file_data);
}

static ::scene::visual::material*
resolve_material()
{
  if (game_instance != NULL && game_instance->assets != NULL) {
    ::scene::visual::material** mat =
      game_instance->assets->materials_map["__default_m3d"];
    if (mat != NULL && *mat != NULL) {
      return *mat;
    }
  }
  return NULL;
}

static bool
build_mesh_geometry(m3d_t* model,
                    ::scene::visual::mesh* mesh,
                    ::scene::armature_ctl* armature)
{
  ::scene::visual::material* mat = resolve_material();
  if (mat == NULL) {
    return false;
  }

  // one slot for each of its materials, in the file's order, and a last one for
  // faces that have none
  bool bareFaces = model->nummaterial == 0;
  for (M3D_INDEX fi = 0; fi < model->numface && !bareFaces; ++fi) {
    bareFaces = model->face[fi].materialid >= model->nummaterial;
  }
  const int numSlots = (int)model->nummaterial + (bareFaces ? 1 : 0);
  for (int si = 0; si < numSlots; ++si) {
    mesh->meshdata.default_mat_refs.push_back(mat->get_reference());
    mesh->meshdata.mat_indices.push_back(structs::list<uint32>());
  }
  mesh->meshdata.uvs.push_back(structs::list<math::vec2>());

  structs::list<math::vec2>& uvs = mesh->meshdata.uvs[0];

  if (armature != NULL) {
    armature->skin_vertex_assoc.clear();
    armature->skin_vertex_weights.clear();
    armature->skin_vertex_assoc.reserve(model->numface * 3);
    armature->skin_vertex_weights.reserve(model->numface * 3);
  }

  for (M3D_INDEX fi = 0; fi < model->numface; ++fi) {
    const m3df_t& face = model->face[fi];
    const math::vec3 corners[3] = {
      m3d_vertex_position(model, face.vertex[0]),
      m3d_vertex_position(model, face.vertex[1]),
      m3d_vertex_position(model, face.vertex[2]),
    };
    math::vec3 faceNormal =
      (corners[1] - corners[0]).cross(corners[2] - corners[0]);
    if (faceNormal.length2() > 1e-8f) {
      faceNormal = faceNormal.normal();
    } else {
      faceNormal = math::vec3(0.0f, 0.0f, 1.0f);
    }

    const uint32 triBase = mesh->meshdata.positions.size();
    for (int ci = 0; ci < 3; ++ci) {
      const M3D_INDEX posIdx = face.vertex[ci];
      const M3D_INDEX normIdx = face.normal[ci];

      mesh->meshdata.positions.push_back(corners[ci]);
      if (normIdx != M3D_UNDEF) {
        mesh->meshdata.normals.push_back(m3d_vertex_normal(model, normIdx));
      } else {
        mesh->meshdata.normals.push_back(faceNormal);
      }
      mesh->meshdata.tangents.push_back(math::vec3(1.0f, 0.0f, 0.0f));
      uvs.push_back(m3d_face_uv(model, face.texcoord[ci]));
      if (armature != NULL) {
        m3ds_t skin = {};
        if (posIdx < model->numvertex) {
          const M3D_INDEX skinIdx = model->vertex[posIdx].skinid;
          if (skinIdx < model->numskin) {
            skin = model->skin[skinIdx];
          }
        }
        math::vec3 assoc;
        math::vec3 weights;
        pack_skin_weights(skin, assoc, weights);
        armature->skin_vertex_assoc.push_back(assoc);
        armature->skin_vertex_weights.push_back(weights);
      }
    }

    const int slot = face.materialid < model->nummaterial
                       ? (int)face.materialid
                       : numSlots - 1;
    structs::list<uint32>& indices = mesh->meshdata.mat_indices[slot];
    indices.push_back(triBase + 0);
    indices.push_back(triBase + 1);
    indices.push_back(triBase + 2);
  }

  mesh->meshdata.make_tangents();
  mesh->use_mesh_collider();

  return mesh->meshdata.positions.size() > 0;
}

static ::scene::armature_ctl*
build_armature(m3d_t* model, ::scene::visual::mesh* mesh)
{
  if (model->numbone == 0 || model->bone == NULL) {
    return NULL;
  }

  ::scene::armature_ctl* armature = new ::scene::armature_ctl();
  armature->name = model->name != NULL ? structs::string(model->name)
                                       : structs::string("m3d_armature");
  armature->id = armature->name;
  armature->skin_mesh_name = mesh->name;
  armature->skin_mesh_ref = mesh;
  armature->bind_shape_matrix.identity();
  armature->local_transform.identity();
  armature->joints.reserve(model->numbone);

  for (M3D_INDEX bi = 0; bi < model->numbone; ++bi) {
    const m3db_t& bone = model->bone[bi];
    ::scene::armature_ctl::armature_joint& joint =
      *armature->joints.push_back(::scene::armature_ctl::armature_joint());

    joint.name = bone.name != NULL ? structs::string(bone.name)
                                   : structs::string("bone");
    joint.id = joint.name;
    joint.index = (uint32)bi;
    joint.ctl = armature;
    joint.parent_joint_index =
      bone.parent == M3D_UNDEF ? cNPOS32 : (uint32)bone.parent;
    joint.inv_bind_transform = mat4_from_m3d_cols(bone.mat4);
    armature->joints_map.set(joint.name, (uint32)bi);
  }

  m3dtr_t* bindPose =
    (m3dtr_t*)M3D_MALLOC(model->numbone * sizeof(m3dtr_t));
  if (bindPose != NULL) {
    for (M3D_INDEX bi = 0; bi < model->numbone; ++bi) {
      bindPose[bi].boneid = bi;
      bindPose[bi].pos = model->bone[bi].pos;
      bindPose[bi].ori = model->bone[bi].ori;
    }

    structs::list<math::mat4> worldMats;
    build_bone_world_mats(model, armature, bindPose, worldMats);

    for (M3D_INDEX bi = 0; bi < model->numbone; ++bi) {
      ::scene::armature_ctl::armature_joint& joint = armature->joints[bi];
      math::mat4 localMat = worldMats[bi];
      const uint32 parent = joint.parent_joint_index;
      if (parent != cNPOS32 && parent < (uint32)worldMats.size()) {
        localMat = worldMats[parent].inverse() * worldMats[bi];
      }
      joint.local_transform = localMat;
    }

    M3D_FREE(bindPose);
  }

  for (M3D_INDEX bi = 0; bi < model->numbone; ++bi) {
    const uint32 parent = armature->joints[bi].parent_joint_index;
    if (parent != cNPOS32 && parent < armature->joints.size()) {
      armature->joints[parent].child_joint_indices.push_back((uint32)bi);
    }
  }

  armature->finalize_skeleton();
  return armature;
}

static void
build_action_animations(m3d_t* model,
                        ::scene::armature_ctl* armature,
                        M3D_INDEX actionIndex,
                        structs::list<::scene::animation*>& outAnimations,
                        bool assignToJoints)
{
  if (armature == NULL || actionIndex >= model->numaction) {
    return;
  }

  const m3da_t& action = model->action[actionIndex];
  const structs::string actionName =
    action.name != NULL ? structs::string(action.name)
                        : structs::string("action");

  m3dtr_t* skeleton =
    (m3dtr_t*)M3D_MALLOC(model->numbone * sizeof(m3dtr_t));
  if (skeleton == NULL) {
    return;
  }

  structs::list<::scene::animation*> jointAnims;
  jointAnims.reserve(model->numbone);
  for (M3D_INDEX bi = 0; bi < model->numbone; ++bi) {
    ::scene::animation* anim = new ::scene::animation();
    anim->id = actionName + "_" + armature->joints[bi].id;
    anim->targetId = armature->joints[bi].id;
    jointAnims.push_back(anim);
    outAnimations.push_back(anim);
    if (assignToJoints) {
      armature->joints[bi].animation = anim;
    }
  }

  for (M3D_INDEX fi = 0; fi < action.numframe; ++fi) {
    m3d_frame(model, actionIndex, fi, skeleton);

    structs::list<math::mat4> worldMats;
    build_bone_world_mats(model, armature, skeleton, worldMats);

    for (M3D_INDEX bi = 0; bi < model->numbone; ++bi) {
      math::mat4 localMat = worldMats[bi];
      const uint32 parent = armature->joints[bi].parent_joint_index;
      if (parent != cNPOS32 && parent < (uint32)worldMats.size()) {
        localMat = worldMats[parent].inverse() * worldMats[bi];
      }

      ::scene::animation::frame frameObj;
      frameObj.timestamp = (float)fi;
      frameObj.transform = localMat;
      frameObj.basis.set_pos(frameObj.transform.getPos());
      frameObj.basis.set_rot(frameObj.transform.getRot());
      jointAnims[bi]->frames.push_back(frameObj);
    }
  }

  M3D_FREE(skeleton);
}

static structs::string
m3d_property_key(uint8_t type)
{
  switch ((int)type) {
    case m3dp_Kd: return "Kd";
    case m3dp_Ka: return "Ka";
    case m3dp_Ks: return "Ks";
    case m3dp_Ns: return "Ns";
    case m3dp_Ke: return "Ke";
    case m3dp_Tf: return "Tf";
    case m3dp_Km: return "Km";
    case m3dp_d: return "d";
    case m3dp_il: return "il";
    case m3dp_Pr: return "Pr";
    case m3dp_Pm: return "Pm";
    case m3dp_Ps: return "Ps";
    case m3dp_Ni: return "Ni";
    case m3dp_Nt: return "Nt";
    case m3dp_map_Kd: return "map_Kd";
    case m3dp_map_Ka: return "map_Ka";
    case m3dp_map_Ks: return "map_Ks";
    case m3dp_map_Ns: return "map_Ns";
    case m3dp_map_Ke: return "map_Ke";
    case m3dp_map_Tf: return "map_Tf";
    case m3dp_map_Km: return "map_Km";
    case m3dp_map_D: return "map_D";
    case m3dp_map_N: return "map_N";
    case m3dp_map_Pr: return "map_Pr";
    case m3dp_map_Pm: return "map_Pm";
    case m3dp_map_Ps: return "map_Ps";
    case m3dp_map_Ni: return "map_Ni";
    case m3dp_map_Nt: return "map_Nt";
    default: {
      char buf[32];
      platf::snprintf(buf, sizeof(buf), "prop_%d", (int)type);
      return structs::string(buf);
    }
  }
}

static property_kind
m3d_property_kind(uint8_t type)
{
  if (type >= m3dp_map_Kd) {
    return M3D_PROP_TEXTURE_MAP;
  }
  switch ((int)type) {
    case m3dp_Kd:
    case m3dp_Ka:
    case m3dp_Ks:
    case m3dp_Ke:
    case m3dp_Tf:
      return M3D_PROP_COLOR;
    case m3dp_il:
      return M3D_PROP_UINT;
    default:
      return M3D_PROP_FLOAT;
  }
}

static math::vec4
m3d_color_to_vec4(uint32_t color)
{
  const uint8_t* b = (const uint8_t*)&color;
  return math::vec4(b[0] / 255.0f,
                    b[1] / 255.0f,
                    b[2] / 255.0f,
                    b[3] / 255.0f);
}

static void
fill_texture_info(m3d_t* model,
                  int texIdx,
                  mesh_metadata& outMeta,
                  material_texture_info& outTex)
{
  outTex.valid = false;
  outTex.index = texIdx;
  outTex.name = NULL_STR;
  outTex.width = 0;
  outTex.height = 0;
  outTex.channels = 0;
  outTex.pixels = NULL;

  if (texIdx < 0 || texIdx >= (int)model->numtexture) {
    return;
  }

  const m3dtx_t& tx = model->texture[texIdx];
  outTex.valid = true;
  outTex.name =
    tx.name != NULL ? structs::string(tx.name) : structs::string("texture");
  outTex.width = (int)tx.w;
  outTex.height = (int)tx.h;
  outTex.channels = tx.f > 0 ? (int)tx.f : 4;

  if (texIdx < outMeta.textures.size()) {
    outTex.pixels = outMeta.textures[texIdx].pixels;
  }
}

static void
extract_metadata(m3d_t* model, mesh_metadata& outMeta)
{
  outMeta.clear();
  outMeta.embedded_asset_count = model != NULL ? (int)model->numinlined : 0;

  for (M3D_INDEX ti = 0; ti < model->numtexture; ++ti) {
    const m3dtx_t& tx = model->texture[ti];
    texture_desc& desc = *outMeta.textures.push_back(texture_desc());
    desc.index = (int)ti;
    desc.name = tx.name != NULL ? structs::string(tx.name)
                                : structs::string("texture");
    desc.width = (int)tx.w;
    desc.height = (int)tx.h;
    desc.channels = tx.f > 0 ? (int)tx.f : 4;
    desc.pixels = NULL;

    if (tx.d != NULL && tx.w > 0 && tx.h > 0 && tx.f > 0) {
      const size_t nbytes = (size_t)tx.w * (size_t)tx.h * (size_t)tx.f;
      uint8_t* pixels = (uint8_t*)M3D_MALLOC(nbytes);
      if (pixels != NULL) {
        memcpy(pixels, tx.d, nbytes);
        outMeta.owned_texture_pixels.push_back(pixels);
        desc.pixels = pixels;
        outMeta.decoded_texture_count++;
      }
    }
  }

  for (M3D_INDEX mi = 0; mi < model->nummaterial; ++mi) {
    const m3dm_t& mat = model->material[mi];
    material_desc& matDesc = *outMeta.materials.push_back(material_desc());
    matDesc.index = (int)mi;
    matDesc.name =
      mat.name != NULL ? structs::string(mat.name) : structs::string("material");

    for (uint8_t pi = 0; pi < mat.numprop; ++pi) {
      const m3dp_t& prop = mat.prop[pi];
      material_property_desc& propDesc =
        *matDesc.properties.push_back(material_property_desc());
      propDesc.m3d_type = (int)prop.type;
      propDesc.key = m3d_property_key(prop.type);
      propDesc.kind = m3d_property_kind(prop.type);
      propDesc.color = math::vec4(0.0f);
      propDesc.scalar = 0.0f;
      propDesc.uint_value = 0;
      propDesc.texture_index = -1;
      propDesc.texture.valid = false;

      switch (propDesc.kind) {
        case M3D_PROP_COLOR:
          propDesc.color = m3d_color_to_vec4(prop.value.color);
          break;
        case M3D_PROP_FLOAT:
          propDesc.scalar = prop.value.fnum;
          break;
        case M3D_PROP_UINT:
          propDesc.uint_value = prop.value.num;
          break;
        case M3D_PROP_TEXTURE_MAP:
          propDesc.texture_index = (int)prop.value.textureid;
          fill_texture_info(
            model, propDesc.texture_index, outMeta, propDesc.texture);
          break;
      }
    }
  }

  for (M3D_INDEX ai = 0; ai < model->numaction; ++ai) {
    const m3da_t& action = model->action[ai];
    action_desc& actDesc = *outMeta.actions.push_back(action_desc());
    actDesc.index = (int)ai;
    actDesc.name = action.name != NULL ? structs::string(action.name)
                                       : structs::string("action");
    actDesc.frame_count = (int)action.numframe;
    actDesc.duration_msec = (int)action.durationmsec;
  }
}

} // namespace

void
mesh_metadata::clear()
{
  for (int pi = 0; pi < owned_texture_pixels.size(); ++pi) {
    M3D_FREE(owned_texture_pixels[pi]);
  }
  owned_texture_pixels.clear_size();
  actions.clear_size();
  materials.clear_size();
  textures.clear_size();
  embedded_asset_count = 0;
  decoded_texture_count = 0;
  source_file = NULL_STR;
  source_mtime = 0;
  fix_up_axis = false;
  load_id = 0;
}

load_result
load_file(const char* filepath, int action_index)
{
  return load_file(filepath, action_index, load_options());
}

load_result
load_file(const char* filepath, int action_index, const load_options& options)
{
  load_result result = {};
  if (filepath == NULL) {
    return result;
  }

  load_options_scope import_scope(options);
  set_m3d_base_dir(filepath);

  unsigned int file_size = 0;
  unsigned char* file_data = NULL;
  if (!read_file_bytes(filepath, &file_data, &file_size)) {
    mLOG(platf::log_type::WARNING,
         "m3d_loader: could not read \"%s\".",
         filepath);
    set_m3d_base_dir(NULL);
    return result;
  }

  m3d_t* model =
    m3d_load(file_data, m3d_read_file_cb, m3d_free_file_cb, NULL);
  if (model == NULL || M3D_ERR_ISFATAL(model->errcode)) {
    set_m3d_base_dir(NULL);
    if (model != NULL) {
      mLOG(platf::log_type::WARNING,
           "m3d_loader: failed to load \"%s\" (err %d).",
           filepath,
           (int)model->errcode);
      release_loaded_file_buffer(model, file_data);
      m3d_free(model);
    } else {
      mLOG(platf::log_type::WARNING,
           "m3d_loader: failed to parse \"%s\".",
           filepath);
      m3d_free_file_cb(file_data);
    }
    return result;
  }
  set_m3d_base_dir(NULL);

  if (model->numface == 0) {
    mLOG(platf::log_type::WARNING,
         "m3d_loader: \"%s\" has no faces.",
         filepath);
    release_loaded_file_buffer(model, file_data);
    m3d_free(model);
    return result;
  }

  const structs::string meshName = model->name != NULL
                                     ? structs::string(model->name)
                                     : structs::string(filepath);
  ::scene::visual::mesh* mesh = new ::scene::visual::mesh(meshName);
  ::scene::armature_ctl* armature =
    model->numbone > 0 ? build_armature(model, mesh) : NULL;

  if (!build_mesh_geometry(model, mesh, armature)) {
    mSAFE_DELETE(mesh);
    mSAFE_DELETE(armature);
    release_loaded_file_buffer(model, file_data);
    m3d_free(model);
    return result;
  }

  if (armature != NULL) {
    mesh->set_armature_ctl(armature);
    if (model->numaction > 0) {
      const int actIdx =
        action_index >= 0 && action_index < (int)model->numaction
          ? action_index
          : 0;
      for (M3D_INDEX ai = 0; ai < model->numaction; ++ai) {
        build_action_animations(model,
                              armature,
                              ai,
                              result.animations,
                              (int)ai == actIdx);
      }
    }
  }

  extract_metadata(model, result.metadata);
  result.action_count = (int)model->numaction;

  result.mesh = mesh;
  result.armature = armature;
  result.ok = true;
  release_loaded_file_buffer(model, file_data);
  m3d_free(model);
  return result;
}

void
transfer_mesh_metadata(mesh_metadata& dst, mesh_metadata& src)
{
  dst.clear();
  dst.actions = src.actions;
  src.actions.clear_size();
  dst.materials = src.materials;
  src.materials.clear_size();
  dst.textures = src.textures;
  src.textures.clear_size();
  dst.owned_texture_pixels = src.owned_texture_pixels;
  src.owned_texture_pixels.clear_size();
  dst.embedded_asset_count = src.embedded_asset_count;
  dst.decoded_texture_count = src.decoded_texture_count;
  dst.source_file = src.source_file;
  dst.source_mtime = src.source_mtime;
  dst.fix_up_axis = src.fix_up_axis;
}

void
free_result(load_result& result)
{
  for (int ai = 0; ai < result.animations.size(); ++ai) {
    mSAFE_DELETE(result.animations[ai]);
  }
  result.animations.clear_size();
  result.metadata.clear();

  if (result.mesh != NULL) {
    result.mesh->set_armature_ctl(NULL);
  }
  mSAFE_DELETE(result.armature);
  mSAFE_DELETE(result.mesh);

  result.mesh = NULL;
  result.armature = NULL;
  result.ok = false;
  result.action_count = 0;
}

} // namespace m3d_loader
} // namespace data
