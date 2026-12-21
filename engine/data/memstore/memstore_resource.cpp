#include "./memstore_resource.h"

#include "../../scene/animations/animation.h"
#include "../../scene/armature/armature_ctl.h"
#include "../../scene/visual/core/material.h"
#include "../../scene/visual/meshes/mesh.h"
#include "../../ui/ui.h"
#include "./memstore.h"

#include "../../structs/functions.h"

namespace data {

const resource_ref&
resource_ref::NULLREF()
{

  static resource_ref null_ref = resource_ref();
  return null_ref;
}

resource_ref::resource_ref(data::memstore* mstore,
                           _size rid,
                           _size bid,
                           res_type type)
  : binid(bid)
  , resid(rid)
  , store(mstore)
  , type(type)
{
}

::scene::visual::material*
resource_ref::as_material() const
{
  if (store == NULL || resid == cNPOS) {
    return NULL;
  }
  if (type != res_type::RESTYPE_MATERIAL &&
      type != res_type::RESTYPE_UNKNOWN) {
    return NULL;
  }
  ASSERT(resid < store->materials_map.size());
  return store->materials_map.values()[resid];
}

::scene::visual::material*
material_ref::as_material() const
{
  return resource_ref::as_material();
}

::scene::visual::mesh*
mesh_ref::as_mesh() const
{
  return resource_ref::as_mesh();
}

gl::texture*
resource_ref::as_texture() const
{
  if (store == NULL || resid == cNPOS || type != res_type::RESTYPE_TEXTURE) {
    return NULL;
  }
  ASSERT(resid < store->textures.size());
  asset<gl::texture>* res = store->textures.values()[resid];
  return res != NULL ? res->get() : NULL;
}

gl::texture_font*
resource_ref::as_texture_font() const
{
  if (store == NULL || resid == cNPOS ||
      type != res_type::RESTYPE_TEXTURE_FONT) {
    return NULL;
  }
  ASSERT(resid < store->texture_fonts.size());
  stored_resource<gl::texture_font>* res = store->texture_fonts.values()[resid];
  return res != NULL ? res->get() : NULL;
}

gl::shader*
resource_ref::as_shader() const
{
  if (store == NULL || resid == cNPOS || type != res_type::RESTYPE_SHADER) {
    return NULL;
  }
  ASSERT(resid < store->shaders.size());
  stored_resource<gl::shader>* res = store->shaders.values()[resid];
  return res != NULL ? res->get() : NULL;
}

gl::shader_code*
resource_ref::as_shader_code() const
{
  if (store == NULL || resid == cNPOS ||
      type != res_type::RESTYPE_SHADER_CODE) {
    return NULL;
  }
  ASSERT(resid < store->shader_codes.size());
  stored_resource<gl::shader_code>* res = store->shader_codes.values()[resid];
  return res != NULL ? res->get() : NULL;
}

gl::shader_program*
resource_ref::as_shader_program() const
{
  if (store == NULL || resid == cNPOS ||
      type != res_type::RESTYPE_SHADER_PROGRAM) {
    return NULL;
  }
  ASSERT(resid < store->shader_programs.size());
  stored_resource<gl::shader_program>* res =
    store->shader_programs.values()[resid];
  return res != NULL ? res->get() : NULL;
}

::scene::visual::mesh*
resource_ref::as_mesh() const
{
  if (store == NULL || resid == cNPOS || binid == cNPOS ||
      type != res_type::RESTYPE_MESHES) {
    return NULL;
  }
  data::bin* bin = store->bins.values()[binid];
  if (bin == NULL || resid >= bin->meshes.size()) {
    return NULL;
  }
  return bin->meshes.values()[resid];
}

::scene::animation*
resource_ref::as_animation() const
{
  if (store == NULL || resid == cNPOS || binid == cNPOS ||
      type != res_type::RESTYPE_ANIMATIONS) {
    return NULL;
  }
  data::bin* bin = store->bins.values()[binid];
  if (bin == NULL || resid >= bin->animations.size()) {
    return NULL;
  }
  return bin->animations.values()[resid];
}

::scene::armature_ctl*
resource_ref::as_controller() const
{
  if (store == NULL || resid == cNPOS || binid == cNPOS ||
      type != res_type::RESTYPE_CONTROLLERS) {
    return NULL;
  }
  data::bin* bin = store->bins.values()[binid];
  if (bin == NULL || resid >= bin->controllers.size()) {
    return NULL;
  }
  return bin->controllers.values()[resid];
}

::ui::screen*
resource_ref::as_ui_screen() const
{
  if (store == NULL || resid == cNPOS ||
      type != res_type::RESTYPE_UI_SCREEN) {
    return NULL;
  }
  ASSERT(resid < store->screens.size());
  stored_resource<::ui::screen>* res = store->screens.values()[resid];
  return res != NULL ? res->get() : NULL;
}

template<>
gl::texture*
resource_ref::get<gl::texture>()
{
  return as_texture();
}

gl::texture*
texture_ref::get_texture()
{
  return resource_ref::get<gl::texture>();
}

void
memstore_resource::bind_to_memstore(data::memstore* store, _size resourceId)
{
  storeref = store;
  id = resourceId;
}

void
memstore_resource::report_usage() const
{
  if (storeref == NULL || id == cNPOS) {
    return;
  }
  _size binIndex = cNPOS;
  if (binref != NULL) {
    binIndex = storeref->bin_index(binref);
  }
  storeref->note_resource_bind(resourceType, id, binIndex);
}

bool
memstore_resource::is_used() const
{
  if (storeref == NULL || id == cNPOS) {
    return false;
  }
  _size binIndex = cNPOS;
  if (binref != NULL) {
    binIndex = storeref->bin_index(binref);
  }
  return storeref->query_resource_used(resourceType, id, binIndex);
}

memstore_resource::memstore_resource(const structs::string& resname,
                                     data::res_type resType,
                                     data::memstore* store,
                                     data::bin* bin)
  : name(resname)
  , binref(bin)
  , storeref(store)
  , resourceType(resType)
  , id(cNPOS)
{
}

memstore_resource::memstore_resource(const memstore_resource& oth)
  : name(oth.name)
  , resourceType(oth.resourceType)
  , binref(oth.binref)
  , storeref(oth.storeref)
  , id(cNPOS)
{
  ASSERT(false);
}

structs::string
resource_ref::get_url() const
{
  if (store == NULL) {
    return structs::string();
  }

  structs::string resname;
  if (type == res_type::RESTYPE_MESHES ||
      type == res_type::RESTYPE_ANIMATIONS ||
      type == res_type::RESTYPE_CONTROLLERS) {
    if (binid == cNPOS || resid == cNPOS || binid >= store->bins.size()) {
      return structs::string();
    }
    data::bin* bin = store->bins.values()[binid];
    if (bin == NULL) {
      return structs::string();
    }
    if (type == res_type::RESTYPE_MESHES) {
      if (resid >= bin->meshes.size()) {
        return structs::string();
      }
      resname = bin->meshes.keyval(resid).first;
    } else if (type == res_type::RESTYPE_ANIMATIONS) {
      if (resid >= bin->animations.size()) {
        return structs::string();
      }
      resname = bin->animations.keyval(resid).first;
    } else {
      if (resid >= bin->controllers.size()) {
        return structs::string();
      }
      resname = bin->controllers.keyval(resid).first;
    }
  } else {
    resname = store->get_resource_name(type, resid);
  }

  structs::string resurl = "";
  if (binid != cNPOS) {
    structs::string collname = store->bins.values()[binid]->id;
    resurl += collname;
    resurl += "/";
  }

  resurl += resname;
  return resurl;
}

resource_ref
memstore_resource::get_reference() const
{
  ASSERT(storeref != NULL);
  if (storeref == NULL) {
    return NULL_RES_REF;
  }
  _size bid_ = cNPOS;
  if (binref != NULL) {
    structs::list<data::bin*>::itt itt = storeref->bins.values().find(binref);
    if (itt != storeref->bins.values().end()) {
      bid_ = itt.index();
    }
  }
  resource_ref resRef = storeref->get_resource_ref(
    binref ? binref->id : NULL_STR, name, resourceType);

  ASSERT(id == resRef.resid);
  return resRef;
}

structs::string
make_resource_url(data::res_type resType,
                  const structs::string& collName,
                  const structs::string& resName)
{
  structs::string url = "";
  if (!collName.is_empty()) {
    url += collName;
    url += "/";
  }
  url += resName;
  return add_type_prefix_to_url(url, resType);
}

structs::string
add_type_prefix_to_url(const structs::string& resurl, data::res_type restype)
{
  if (restype == res_type::RESTYPE_UNKNOWN) {
    return resurl;
  }
  structs::string typeStr = res_type_to_string(restype);
  structs::string resString = "(";
  resString += typeStr + ")" + resurl;
  return resString;
}

data::res_type
string_to_res_type(const structs::string& typeStr)
{
  if (typeStr == "tex")
    return data::res_type::RESTYPE_TEXTURE;
  if (typeStr == "mat")
    return data::res_type::RESTYPE_MATERIAL;
  if (typeStr == "mesh")
    return data::res_type::RESTYPE_MESHES;
  if (typeStr == "shad")
    return data::res_type::RESTYPE_SHADER;
  if (typeStr == "shcode")
    return data::res_type::RESTYPE_SHADER_CODE;
  if (typeStr == "shprog")
    return data::res_type::RESTYPE_SHADER_PROGRAM;
  if (typeStr == "font")
    return data::res_type::RESTYPE_TEXTURE_FONT;
  if (typeStr == "ui")
    return data::res_type::RESTYPE_UI_SCREEN;
  if (typeStr == "anim")
    return data::res_type::RESTYPE_ANIMATIONS;
  if (typeStr == "ctl")
    return data::res_type::RESTYPE_CONTROLLERS;
  return data::res_type::RESTYPE_UNKNOWN;
}

structs::string
res_type_to_string(data::res_type resType)
{
  switch (resType) {
    case data::res_type::RESTYPE_TEXTURE:
      return "tex";
    case data::res_type::RESTYPE_MATERIAL:
      return "mat";
    case data::res_type::RESTYPE_MESHES:
      return "mesh";
    case data::res_type::RESTYPE_SHADER:
      return "shad";
    case data::res_type::RESTYPE_SHADER_CODE:
      return "shcode";
    case data::res_type::RESTYPE_SHADER_PROGRAM:
      return "shprog";
    case data::res_type::RESTYPE_TEXTURE_FONT:
      return "font";
    case data::res_type::RESTYPE_UI_SCREEN:
      return "ui";
    case data::res_type::RESTYPE_ANIMATIONS:
      return "anim";
    case data::res_type::RESTYPE_CONTROLLERS:
      return "ctl";
    default:
      return "?";
  }
}

void
deconstruct_res_url(const structs::string& resurl,
                    structs::string& collname,
                    structs::string& resname,
                    data::res_type& restype)
{
  structs::string url = resurl;

  if (url.starts_with("(") && url.contains(")")) {
    _size closeParen = url.find(")");
    structs::string typeStr = url.substr(1, closeParen - 1);
    restype = string_to_res_type(typeStr);
    url = url.substr(closeParen + 1);
  } else {
    restype = data::res_type::RESTYPE_UNKNOWN;
  }

  const _size slash = url.find("/");
  if (slash == cNPOS) {
    collname = NULL_STR;
    resname = url;
    return;
  }
  collname = url.substr(0, slash);
  resname = url.substr(slash + 1);
}

}
