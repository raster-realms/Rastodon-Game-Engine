#include "../../scene.h"
#include "../../scene/visual/core/m3d_material.h"
#include "./assets.h"
#include "./assets_reload_stale_impl.h"

namespace data {
namespace {

static bool
is_albedo_tex_key(const structs::string& key)
{
  return key == "texture0" || key == "map_Kd" || key == "map_kd" ||
         key == "albedo";
}

static void
alias_albedo_texmap_to_texture0(::scene::visual::material* mat_)
{
  if (mat_ == NULL) {
    return;
  }
  if (mat_->vars.uniforms_texmap.find_index("texture0") != cNPOS) {
    return;
  }
  const _size kdIdx = mat_->vars.uniforms_texmap.find_index("map_Kd");
  const _size kdAltIdx = mat_->vars.uniforms_texmap.find_index("map_kd");
  const _size idx = kdIdx != cNPOS ? kdIdx : kdAltIdx;
  if (idx == cNPOS) {
    return;
  }
  const gl::texture_binding& src = mat_->vars.uniforms_texmap.values()[idx].first;
  gl::texture_binding binding(src.first, 0);
  mat_->vars.set_texmap("texture0", binding);
}

static void
apply_texture0_crop_tile(::scene::visual::material* mat_,
                         data::json::object& matobj,
                         const asset_load_args& largs,
                         const structs::string& texName)
{
  if (mat_ == NULL || texName.is_empty()) {
    return;
  }
  // look up through map() so missing keys are not inserted as NIL values
  data::json::value* propsVal = matobj.map()["properties"];
  if (propsVal != NULL && propsVal->type() == data::json::value::TYPE_OBJECT) {
    data::json::object& props = propsVal->unwrap<data::json::object>();
    if (props.map()["offset0"] != NULL || props.map()["scale0"] != NULL) {
      return;
    }
  }
  data::asset<gl::texture>** slot = largs.store->textures[texName];
  if (slot == NULL || *slot == NULL) {
    return;
  }
  const float* crop = (*slot)->crop();
  const float* tile = (*slot)->tile();
  const bool cropped = crop[0] != 0.0f || crop[1] != 0.0f || crop[2] != 1.0f ||
                       crop[3] != 1.0f;
  const bool tiled = tile[0] != 1.0f || tile[1] != 1.0f;
  if (!cropped && !tiled) {
    return;
  }
  math::vec3 scale(crop[2] * tile[0], crop[3] * tile[1], 1.0f);
  math::vec3 offset(crop[0] - 0.5f + scale.x * 0.5f,
                    1.5f - scale.y * 0.5f - crop[1],
                    0.0f);
  mat_->vars.set_vec3("scale0", scale);
  mat_->vars.set_vec3("offset0", offset);
}

} // namespace

static bool
apply_material_json(::scene::visual::material* mat_,
                    data::json::object& matobj,
                    const asset_load_args& largs)
{
  structs::string& shaderId = matobj["shader"].unwrap<structs::string>();
  stored_resource<gl::shader>** shaderObj = largs.store->shaders[shaderId];
  if (shaderObj == NULL) {
    return false;
  }
  mat_->set_shader((*shaderObj)->get());

  if (matobj.map()["textures"] != NULL) {
    data::json::object& texturesAssocArr =
      matobj["textures"].unwrap<data::json::object>();
    for (int texi = 0; texi < texturesAssocArr.map().size(); texi++) {
      auto texKeyVal = texturesAssocArr.map().keyval(texi);

      structs::string& texName = texKeyVal.second.unwrap<structs::string>();
      const resource_ref texRes = largs.store->get_resource_ref(
        NULL_STR, texName, data::res_type::RESTYPE_TEXTURE);

      if (texRes == NULL_RES_REF) {
        return false;
      }
      texture_ref matTexRef(texRes);
      const int bindUnit = is_albedo_tex_key(texKeyVal.first) ? 0 : (int)texi;
      gl::texture_binding texBinding = gl::texture_binding(matTexRef, bindUnit);
      mat_->vars.set_texmap(texKeyVal.first, texBinding);
      if (is_albedo_tex_key(texKeyVal.first)) {
        apply_texture0_crop_tile(mat_, matobj, largs, texName);
      }
    }
    alias_albedo_texmap_to_texture0(mat_);
  }

  if (matobj.map()["properties"] != NULL) {
    data::json::object& propsAssocArr =
      matobj["properties"].unwrap<data::json::object>();

    const auto& props_keyvals__ = propsAssocArr.map();
    for (int pexi = 0; pexi < props_keyvals__.size(); pexi++) {
      auto keyval__ = props_keyvals__.keyval(pexi);
      if (keyval__.second.type() == json::value::TYPE_ARRAY) {
        json::array& propval = keyval__.second.unwrap<json::array>();
        if (propval.size() == 4) {
          math::vec4 vec = math::vec4(propval[0].unwrap<double>(),
                                      propval[1].unwrap<double>(),
                                      propval[2].unwrap<double>(),
                                      propval[3].unwrap<double>());
          mat_->vars.set_vec4(keyval__.first, vec);
        } else if (propval.size() == 3) {
          math::vec3 vec = math::vec3(propval[0].unwrap<double>(),
                                      propval[1].unwrap<double>(),
                                      propval[2].unwrap<double>());
          mat_->vars.set_vec3(keyval__.first, vec);
        } else {
          ASSERT(false);
          return false;
        }
      } else if (keyval__.second.type() == json::value::TYPE_NUMBER) {
        float propval = keyval__.second.unwrap<double>();
        mat_->vars.set_float(keyval__.first, propval);
      } else {
        ASSERT(false);
        return false;
      }
    }
  }

  mat_->is_translucent = false;
  if (matobj["translucent"].type() != data::json::value::TYPE_NIL) {
    double& isTransl_ = matobj["translucent"].unwrap<double>();
    mat_->is_translucent = isTransl_ > 0.0f;
  }

  mat_->priority = 0.0f;
  if (matobj["priority"].type() != data::json::value::TYPE_NIL) {
    double& prior = matobj["priority"].unwrap<double>();
    mat_->priority = prior;
  }

  ASSERT(mat_->priority < 1e3);
  mat_->priority = (mat_->is_translucent * 1e6) + (mat_->priority * 1e3) +
                   mat_->id;

  ::scene::visual::complete_m3d_material(mat_);
  return true;
}

bool
load_materials(data::json::object& assetsObj, const asset_load_args& largs)
{
  LARGS_VALID(largs);

  if (assetsObj["materials"].type() == data::json::value::TYPE_NIL) {
    return true;
  }
  data::json::array& materialsArr =
    assetsObj["materials"].unwrap<data::json::array>();

  structs::hashmap<structs::string, bool> present(32);
  bool ok = true;

  for (int mati = 0; mati < materialsArr.size(); mati++) {
    data::json::object& matobj =
      materialsArr[mati].unwrap<data::json::object>();

    structs::string& matName = matobj["name"].unwrap<structs::string>();
    present.set(matName, true);

    ::scene::visual::material* mat_ = NULL;
    ::scene::visual::material** existing = largs.store->materials_map[matName];
    if (existing != NULL) {
      mat_ = *existing;
      mat_->vars.clear_uniform_values();
    } else {
      mat_ = new ::scene::visual::material(matName);
    }

    if (!apply_material_json(mat_, matobj, largs)) {
      mLOG(platf::log_type::WARNING,
           "Material \"%s\" is not loaded, its shader or a texture is missing.",
           matName.cstr());
      if (existing == NULL) {
        delete mat_;
      }
      ok = false;
      continue; // the others can still be good
    }
    mat_->is_stale = false;
    mat_->owning_assets_file = largs.parent_filename;

    if (existing == NULL) {
      largs.store->add_material(mat_);
    }
  }

  if (largs.is_reload) {
    mark_absent_resources_stale<::scene::visual::material>(
      largs.store->materials_map, present, largs.parent_filename);
  }

  return ok;
}

}
