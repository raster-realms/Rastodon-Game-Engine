#include "../bin/helpers.h"
#include "./memstore.h"

#include "../../structs/functions.h"


#include "../../scene/visual/core/material.h"
#include "./memstore_resource.h"

namespace data {

#define APPEND_NAMES_LIST(coll, typ, list, addit)                              \
  for (int pi = 0; pi < coll.size(); pi++) {                                   \
    typ* ob = coll.values()[pi]##addit;                                        \
    if (ob != NULL) { /* (NULL: an empty place) */                             \
      list.push_back(ob->get_reference().get_url());                           \
    }                                                                          \
  }

#define APPEND_STORED_LIST(coll, list)                                         \
  for (int pi = 0; pi < coll.size(); pi++) {                                   \
    if (coll.values()[pi] != NULL) {                                           \
      list.push_back(coll.values()[pi]->get_reference().get_url());            \
    }                                                                          \
  }

void
memstore::append_res_urls_to_list(data::res_type resType,
                                  structs::list<structs::string>& idslist,
                                  bool addTypePrefix)
{
  switch (resType) {
    case data::res_type::RESTYPE_MATERIAL: {
      APPEND_NAMES_LIST(materials_map, ::scene::visual::material, idslist, )
    } break;
    case data::res_type::RESTYPE_TEXTURE: {
      APPEND_STORED_LIST(textures, idslist)
    } break;
    case data::res_type::RESTYPE_TEXTURE_FONT: {
      APPEND_STORED_LIST(texture_fonts, idslist)
    } break;
    case data::res_type::RESTYPE_SHADER: {
      APPEND_STORED_LIST(shaders, idslist)
    } break;
    case data::res_type::RESTYPE_SHADER_CODE: {
      APPEND_STORED_LIST(shader_codes, idslist)
    } break;
    case data::res_type::RESTYPE_SHADER_PROGRAM: {
      APPEND_STORED_LIST(shader_programs, idslist)
    } break;
    case data::res_type::RESTYPE_UI_SCREEN: {
      APPEND_STORED_LIST(screens, idslist)
    } break;
    default: {
      ASSERT(false);
    }
  }
}

#undef APPEND_NAMES_LIST
#undef APPEND_STORED_LIST

static data::res_type
infer_res_type_from_url_parts(data::memstore* store,
                              const structs::string& resCollName,
                              const structs::string& resName,
                              data::res_type resType)
{
  if (resType != data::res_type::RESTYPE_UNKNOWN) {
    return resType;
  }
  if (!resCollName.is_empty() && !resName.is_empty()) {
    return data::res_type::RESTYPE_MESHES;
  }
  if (resName.is_empty()) {
    return data::res_type::RESTYPE_UNKNOWN;
  }
  if (store->materials_map.find_index(resName) != cNPOS) {
    return data::res_type::RESTYPE_MATERIAL;
  }
  if (store->textures.find_index(resName) != cNPOS) {
    return data::res_type::RESTYPE_TEXTURE;
  }
  if (store->shaders.find_index(resName) != cNPOS) {
    return data::res_type::RESTYPE_SHADER;
  }
  return data::res_type::RESTYPE_UNKNOWN;
}

resource_ref
memstore::get_resource_ref(const structs::string& resCollName,
                           const structs::string& resName,
                           data::res_type resType)
{
  resType = infer_res_type_from_url_parts(this, resCollName, resName, resType);

  _size binid = cNPOS;
  if (!resCollName.is_empty()) {
    binid = bins.find_index(resCollName);
  }

  switch (resType) {
    case data::res_type::RESTYPE_TEXTURE: {
      _size resid = textures.find_index(resName);
      if (resid == cNPOS) {
        return NULL_RES_REF;
      }
      return resource_ref(this, resid, binid, resType);
    } break;
    case data::res_type::RESTYPE_MATERIAL: {
      _size resid = materials_map.find_index(resName);
      if (resid == cNPOS) {
        return NULL_RES_REF;
      }
      return resource_ref(this, resid, binid, resType);
    } break;
    case data::res_type::RESTYPE_TEXTURE_FONT: {
      _size resid = texture_fonts.find_index(resName);
      return resource_ref(this, resid, binid, resType);
    } break;
    case data::res_type::RESTYPE_SHADER: {
      _size resid = shaders.find_index(resName);
      return resource_ref(this, resid, binid, resType);
    } break;
    case data::res_type::RESTYPE_SHADER_CODE: {
      _size resid = shader_codes.find_index(resName);
      return resource_ref(this, resid, binid, resType);
    } break;
    case data::res_type::RESTYPE_SHADER_PROGRAM: {
      _size resid = shader_programs.find_index(resName);
      return resource_ref(this, resid, binid, resType);
    } break;
    case data::res_type::RESTYPE_UI_SCREEN: {
      _size resid = screens.find_index(resName);
      return resource_ref(this, resid, binid, resType);
    } break;
    case data::res_type::RESTYPE_MESHES: {
      if (binid == cNPOS) {
        return NULL_RES_REF;
      }
      data::bin* bin = bins.values()[binid];
      _size resid = bin->meshes.find_index(resName);
      if (resid == cNPOS) {
        return NULL_RES_REF;
      }
      return resource_ref(this, resid, binid, resType);
    } break;
    case data::res_type::RESTYPE_ANIMATIONS: {
      if (binid == cNPOS) {
        return NULL_RES_REF;
      }
      data::bin* bin = bins.values()[binid];
      _size resid = bin->animations.find_index(resName);
      if (resid == cNPOS) {
        return NULL_RES_REF;
      }
      return resource_ref(this, resid, binid, resType);
    } break;
    case data::res_type::RESTYPE_CONTROLLERS: {
      if (binid == cNPOS) {
        return NULL_RES_REF;
      }
      data::bin* bin = bins.values()[binid];
      _size resid = bin->controllers.find_index(resName);
      if (resid == cNPOS) {
        return NULL_RES_REF;
      }
      return resource_ref(this, resid, binid, resType);
    } break;
    default: {
      return NULL_RES_REF;
    }
  }

  return NULL_RES_REF;
}

data::resource_ref
memstore::get_resource_ref(const structs::string& resurl)
{
  structs::string resCollName, resName;
  data::res_type resType = data::res_type::RESTYPE_UNKNOWN;
  deconstruct_res_url(resurl, resCollName, resName, resType);
  return data::memstore::global.get_resource_ref(resCollName, resName, resType);
}
}
