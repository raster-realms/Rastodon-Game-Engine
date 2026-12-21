#ifndef ENGINE_DATA_M3D_M3D_LOADER_H_
#define ENGINE_DATA_M3D_M3D_LOADER_H_

#include <engine/math/vec4.h>
#include <engine/scene/armature/armature_ctl.h>
#include <engine/scene/visual/meshes/mesh.h>
#include <engine/structs/list.h>
#include <engine/structs/string.h>

namespace scene {
class animation;
}

namespace data {
namespace m3d_loader {

enum property_kind
{
  M3D_PROP_COLOR = 0,
  M3D_PROP_FLOAT = 1,
  M3D_PROP_UINT = 2,
  M3D_PROP_TEXTURE_MAP = 3
};

struct material_texture_info
{
  bool valid;
  int index;
  structs::string name;
  int width;
  int height;
  int channels;
  const uint8_t* pixels;
};

struct material_property_desc
{
  structs::string key;
  property_kind kind;
  int m3d_type;
  math::vec4 color;
  float scalar;
  uint32_t uint_value;
  int texture_index;
  material_texture_info texture;
};

struct material_desc
{
  int index;
  structs::string name;
  structs::list<material_property_desc> properties;
};

struct action_desc
{
  int index;
  structs::string name;
  int frame_count;
  int duration_msec;
};

struct texture_desc
{
  int index;
  structs::string name;
  int width;
  int height;
  int channels;
  const uint8_t* pixels;
};

struct mesh_metadata
{
  structs::list<action_desc> actions;
  structs::list<material_desc> materials;
  structs::list<texture_desc> textures;
  structs::list<uint8_t*> owned_texture_pixels;
  int embedded_asset_count;
  int decoded_texture_count;

  // where it was read from, to see if it has to be read again
  structs::string source_file;
  int64 source_mtime;
  bool fix_up_axis;
  // of the memstore, another one each time the mesh is read
  uint32 load_id;

  void clear();
};

void transfer_mesh_metadata(mesh_metadata& dst, mesh_metadata& src);

struct load_result
{
  ::scene::visual::mesh* mesh;
  ::scene::armature_ctl* armature;
  structs::list<::scene::animation*> animations;
  mesh_metadata metadata;
  int action_count;
  bool ok;
};

struct load_options
{
  bool fix_up_axis;

  load_options()
    : fix_up_axis(false)
  {}
};

load_result load_file(const char* filepath, int action_index = 0);
load_result load_file(const char* filepath,
                      int action_index,
                      const load_options& options);
void free_result(load_result& result);

} // namespace m3d_loader
} // namespace data

#endif
