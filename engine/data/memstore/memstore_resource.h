#ifndef ENGINE_DATA_MEMSTORE_RESOURCE_H_
#define ENGINE_DATA_MEMSTORE_RESOURCE_H_

#include "../../ext.h"
#include "platforms/gles/common/texture.h"
#include "../../macros.h"
#include "../../structs.h"
#include "./enums.h"

namespace scene {
namespace visual {
class material;
class mesh;
}
class animation;
class armature_ctl;
}

namespace gl {
class texture;
class texture_font;
class shader;
class shader_code;
class shader_program;
}

namespace ui {
class screen;
}

namespace data {

struct asset_file_node
{
  structs::string name;
  asset_file_type file_type;
  bool is_loaded_successfully;
  int64 source_mtime_seconds;
  structs::list<structs::string> load_data_dirs;
  structs::list<asset_file_node*> children;

  asset_file_node(const structs::string& _name,
                  asset_file_type fileType = asset_file_type::ASSETFILE_UNKNOWN)
    : name(_name)
    , file_type(fileType)
    , is_loaded_successfully(false)
    , source_mtime_seconds(0)
  {
  }

  ~asset_file_node()
  {
    for (auto child : children) {
      mSAFE_DELETE(child);
    }
  }
};

class bin;
class memstore;

#define NULL_RES_REF resource_ref::NULLREF()

data::res_type
string_to_res_type(const structs::string& typeStr);

structs::string
res_type_to_string(data::res_type resType);

structs::string
add_type_prefix_to_url(const structs::string& resurl, data::res_type restype);

structs::string
make_resource_url(data::res_type resType,
                  const structs::string& collName,
                  const structs::string& resName);

// "(type)bin/name" or "(type)name", the type can be left out
void
deconstruct_res_url(const structs::string& resurl,
                    structs::string& collname,
                    structs::string& resname,
                    data::res_type& restype);

class resource_ref
{
public:
  static const resource_ref& NULLREF();

  resource_ref(data::memstore* mstore = NULL,
               _size rid = cNPOS,
               _size bid = cNPOS,
               res_type type = res_type::RESTYPE_UNKNOWN);

  inline bool operator==(const resource_ref& oth) const
  {
    return (store == oth.store && resid == oth.resid && binid == oth.binid &&
            type == oth.type);
  }
  inline bool operator!=(const resource_ref& oth) const
  {
    return !(*this == oth);
  }

  structs::string get_url() const;
  ::scene::visual::material* as_material() const;
  gl::texture* as_texture() const;
  gl::texture_font* as_texture_font() const;
  gl::shader* as_shader() const;
  gl::shader_code* as_shader_code() const;
  gl::shader_program* as_shader_program() const;
  ::ui::screen* as_ui_screen() const;
  ::scene::visual::mesh* as_mesh() const;
  ::scene::animation* as_animation() const;
  ::scene::armature_ctl* as_controller() const;

  template<typename T>
  T* get();

  _size binid, resid;
  data::memstore* store;
  res_type type;
};

class texture_ref : public resource_ref
{
public:
  texture_ref(data::memstore* mstore = NULL,
              _size rid = cNPOS,
              _size bid = cNPOS)
    : resource_ref(mstore, rid, bid, res_type::RESTYPE_TEXTURE)
  {
  }

  texture_ref(const resource_ref& ref)
    : resource_ref(ref.store, ref.resid, ref.binid, ref.type)
  {
    ASSERT(ref.type == res_type::RESTYPE_TEXTURE);
  }

  gl::texture* get_texture();
};

class material_ref : public resource_ref
{
public:
  material_ref(data::memstore* mstore = NULL,
               _size rid = cNPOS,
               _size bid = cNPOS)
    : resource_ref(mstore, rid, bid, res_type::RESTYPE_MATERIAL)
  {
  }

  material_ref(const resource_ref& ref)
    : resource_ref(ref.store, ref.resid, ref.binid, ref.type)
  {
    ASSERT(ref.type == res_type::RESTYPE_MATERIAL ||
           ref.type == res_type::RESTYPE_UNKNOWN);
  }

  ::scene::visual::material* as_material() const;
};

class mesh_ref : public resource_ref
{
public:
  mesh_ref(data::memstore* mstore = NULL, _size rid = cNPOS, _size bid = cNPOS)
    : resource_ref(mstore, rid, bid, res_type::RESTYPE_MESHES)
  {
  }

  mesh_ref(const resource_ref& ref)
    : resource_ref(ref.store, ref.resid, ref.binid, ref.type)
  {
    ASSERT(ref.type == res_type::RESTYPE_MESHES ||
           ref.type == res_type::RESTYPE_UNKNOWN);
  }

  ::scene::visual::mesh* as_mesh() const;
};

class memstore_resource
{
public:
  memstore_resource(const structs::string& resname,
                    data::res_type resType,
                    data::memstore* store = NULL,
                    data::bin* bin = NULL);
  memstore_resource(const memstore_resource& oth);

  structs::string name;
  _size id;
  data::bin* binref;
  data::memstore* storeref;
  data::res_type resourceType;
  bool is_stale = false;
  structs::string owning_assets_file = NULL_STR;

  virtual resource_ref get_reference() const;

  void bind_to_memstore(data::memstore* store, _size resourceId);

  void report_usage() const;
  bool is_used() const;
};

template<typename T>
class stored_resource : public memstore_resource
{
public:
  stored_resource(const structs::string& resname,
                  T* resource,
                  data::res_type resType,
                  data::memstore* store = NULL)
    : memstore_resource(resname, resType, store)
    , value_(resource)
  {
  }

  ~stored_resource() { mSAFE_DELETE(value_); }

  T* get() const { return value_; }
  void set(T* resource) { value_ = resource; }

  T* operator->() const { return value_; }
  operator T*() const { return value_; }

  resource_ref get_reference() const override
  {
    return memstore_resource::get_reference();
  }

private:
  T* value_;
};

/// This class is a wrapper for memstore resources, that provides extra
/// functionality for tracking the assets related to the resources.
template<typename T>
class asset : public memstore_resource
{
private:
  friend class memstore;
  friend class resource_ref;

public:
  asset()
    : memstore_resource(NULL_STR, res_type::RESTYPE_TEXTURE)
    , m_active_slot(0)
  {
  }

  void release_resources()
  {
    if (m_resources[0] != NULL && m_resources[0] == m_resources[1]) {
      m_resources[0]->set_usage_memstore_asset(NULL);
      mSAFE_DELETE(m_resources[0]);
      m_resources[0] = NULL;
      m_resources[1] = NULL;
      return;
    }
  for (int i = 0; i < 2; ++i) {
      if (m_resources[i] != NULL) {
        m_resources[i]->set_usage_memstore_asset(NULL);
        mSAFE_DELETE(m_resources[i]);
        m_resources[i] = NULL;
      }
    }
  }

  ~asset()
  {
    release_resources();
  }

  resource_ref get_reference() const override
  {
    return memstore_resource::get_reference();
  }

  inline structs::string asset_file_source() const
  {
    return m_asset_file_source;
  }

  inline const structs::string& disk_path() const { return m_disk_path; }

  void set_crop_tile(const float* crop, const float* tile)
  {
    if (crop != NULL) {
      m_crop[0] = crop[0];
      m_crop[1] = crop[1];
      m_crop[2] = crop[2];
      m_crop[3] = crop[3];
    }
    if (tile != NULL) {
      m_tile[0] = tile[0];
      m_tile[1] = tile[1];
    }
  }

  const float* crop() const { return m_crop; }
  const float* tile() const { return m_tile; }


protected:
  T* get() const { return m_resources[m_active_slot]; }

  bool reload(T* newResource)
  {
    if (newResource != NULL) {
      if (newResource == m_resources[m_active_slot]) {
        return true;
      }
      const int inactiveSlot = 1 - m_active_slot;
      if (newResource == m_resources[inactiveSlot]) {
        m_active_slot = inactiveSlot;
        return true;
      }
    }

    int inactiveSlot = 1 - m_active_slot;

    mSAFE_DELETE(m_resources[inactiveSlot]);

    m_resources[inactiveSlot] = newResource;

    if (newResource != NULL) {
      m_active_slot = inactiveSlot;
      return true;
    }

    if (!m_resources[m_active_slot]) {
      m_active_slot = inactiveSlot;
    }

    return false;
  }

  void destroy_resource()
  {
    release_resources();
    m_active_slot = 0;
  }

  structs::string m_asset_file_source = NULL_STR;
  structs::string m_asset_relative_path = NULL_STR;
  structs::string m_disk_path = NULL_STR;
  uint32 m_nframes = 1;
  uint32 m_ncols = 0;
  gl::texture::tex_params m_tex_params;
  uint32 m_mesh_load_id = 0; // mesh_metadata::load_id, for a texture in a mesh file
  int m_mesh_texture_index = -1;
  float m_crop[4] = {0.0f, 0.0f, 1.0f, 1.0f};
  float m_tile[2] = {1.0f, 1.0f};
  T* m_resources[2] = { NULL, NULL };
  int m_active_slot;
};

}

#endif