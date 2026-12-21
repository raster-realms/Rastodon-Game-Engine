#include "./assets.h"
#include <engine/rend/gl_constants.h>
#include "./assets_reload_stale_impl.h"

#include <string.h>

namespace data {
namespace {

static const char*
tex_json_str(data::json::object& obj, const char* key)
{
  if (obj[key].type() != data::json::value::TYPE_STRING) {
    return NULL;
  }
  return obj[key].unwrap<structs::string>().cstr();
}

static int32
wrap_from_name(const char* name, int32 fallback)
{
  if (name == NULL || name[0] == '\0') {
    return fallback;
  }
  if (strcmp(name, "clamp") == 0 || strcmp(name, "clamp_to_edge") == 0) {
    return rend::consts::WRAP_CLAMP_TO_EDGE;
  }
  if (strcmp(name, "mirror") == 0 || strcmp(name, "mirrored_repeat") == 0) {
    return rend::consts::WRAP_MIRRORED_REPEAT;
  }
  if (strcmp(name, "repeat") == 0) {
    return rend::consts::WRAP_REPEAT;
  }
  return fallback;
}

static float
filter_from_name(const char* name, float fallback, bool minFilter)
{
  if (name == NULL || name[0] == '\0') {
    return fallback;
  }
  if (strcmp(name, "nearest") == 0) {
    return rend::consts::FILTER_NEAREST;
  }
  if (strcmp(name, "linear") == 0) {
    return rend::consts::FILTER_LINEAR;
  }
  if (strcmp(name, "mipmap") == 0) {
    return minFilter ? (float)rend::consts::FILTER_LINEAR_MIPMAP_LINEAR : (float)rend::consts::FILTER_LINEAR;
  }
  return fallback;
}

static void
read_vec_floats(data::json::value& val, float* out, int n, const float* fallback)
{
  for (int i = 0; i < n; ++i) {
    out[i] = fallback[i];
  }
  if (val.type() == data::json::value::TYPE_NUMBER && n > 0) {
    out[0] = (float)val.unwrap<double>();
    return;
  }
  if (val.type() != data::json::value::TYPE_ARRAY) {
    return;
  }
  data::json::array& arr = val.unwrap<data::json::array>();
  const int count = arr.size() < n ? arr.size() : n;
  for (int i = 0; i < count; ++i) {
    if (arr[i].type() == data::json::value::TYPE_NUMBER) {
      out[i] = (float)arr[i].unwrap<double>();
    }
  }
}

} // namespace

bool
load_textures(data::json::object& assetsObj, const asset_load_args& largs)
{
  LARGS_VALID(largs);

  if (assetsObj["textures"].type() == data::json::value::TYPE_NIL) {
    return true;
  }

  data::json::array& texturesArr =
    assetsObj["textures"].unwrap<data::json::array>();
  structs::hashmap<structs::string, bool> present(32);
  for (int mati = 0; mati < texturesArr.size(); mati++) {
    data::json::object& texobj = texturesArr[mati].unwrap<data::json::object>();

    structs::string& texname = texobj["name"].unwrap<structs::string>();
    present.set(texname, true);

    structs::string& texfile = texobj["file"].unwrap<structs::string>();

    uint32 nframes = 1;
    uint32 ncols = 0;
    if (texobj["nframes"].type() != data::json::value::TYPE_NIL) {
      nframes = math::floor(texobj["nframes"].unwrap<double>());
    }
    if (texobj["ncols"].type() != data::json::value::TYPE_NIL) {
      ncols = math::floor(texobj["ncols"].unwrap<double>());
    }

    gl::texture::tex_params texparams_ = gl::texture::tex_params();
    texparams_.minfilter = rend::consts::FILTER_LINEAR_MIPMAP_LINEAR;
    const char* wrapBoth = tex_json_str(texobj, "wrap");
    texparams_.wraps = wrap_from_name(wrapBoth, texparams_.wraps);
    texparams_.wrapt = wrap_from_name(wrapBoth, texparams_.wrapt);
    texparams_.wraps = wrap_from_name(tex_json_str(texobj, "wrap_s"), texparams_.wraps);
    texparams_.wrapt = wrap_from_name(tex_json_str(texobj, "wrap_t"), texparams_.wrapt);
    const char* filterBoth = tex_json_str(texobj, "filter");
    texparams_.minfilter =
      filter_from_name(filterBoth, texparams_.minfilter, true);
    texparams_.magfilter =
      filter_from_name(filterBoth, texparams_.magfilter, false);
    texparams_.minfilter =
      filter_from_name(tex_json_str(texobj, "min_filter"), texparams_.minfilter, true);
    texparams_.magfilter =
      filter_from_name(tex_json_str(texobj, "mag_filter"), texparams_.magfilter, false);

    float crop[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    float tile[2] = {1.0f, 1.0f};
    read_vec_floats(texobj["crop"], crop, 4, crop);
    read_vec_floats(texobj["tile"], tile, 2, tile);

    structs::string texturesFileSource = largs.parent_filename;
    const char* texPath = texfile.cstr();
    const bool embedded =
      texPath != NULL && strncmp(texPath, "embedded:", 9) == 0;
    if (embedded) {
      if (!largs.store->load_embedded_texture(texname,
                                              texfile,
                                              &texturesFileSource,
                                              texparams_,
                                              &texfile)) {
        return false;
      }
    } else {
      const structs::string texFileName =
        resolve_asset_full_filename(texfile, largs);
      if (texFileName.is_empty()) {
        return false;
      }
      if (!largs.store->load_texture(texname,
                                     texFileName,
                                     &texturesFileSource,
                                     texparams_,
                                     nframes,
                                     ncols,
                                     &texfile)) {
        return false;
      }
    }
    data::asset<gl::texture>** slot = largs.store->textures[texname];
    if (slot != NULL && *slot != NULL) {
      (*slot)->set_crop_tile(crop, tile);
    }
  }

  if (largs.is_reload) {
    mark_absent_resources_stale<data::asset<gl::texture>>(
      largs.store->textures, present, largs.parent_filename);
  }

  return true;
}

bool
load_fonts(data::json::object& assetsObj, const asset_load_args& largs)
{
  LARGS_VALID(largs);

  if (assetsObj["fonts"].type() == data::json::value::TYPE_NIL) {
    return true;
  }

  data::json::array& fonts_ = assetsObj["fonts"].unwrap<data::json::array>();
  structs::hashmap<structs::string, bool> present(32);
  for (int itt = 0; itt < fonts_.size(); itt++) {
    data::json::object& fontobj = fonts_[itt].unwrap<data::json::object>();

    // parse name
    structs::string& fontname = fontobj["name"].unwrap<structs::string>();
    present.set(fontname, true);
    // parse font filename
    structs::string& fontfilename = fontobj["file"].unwrap<structs::string>();


    const structs::string texFontFileName =
      resolve_asset_full_filename(fontfilename, largs);
    if (texFontFileName.is_empty()) {
      return false;
    }
    if (!largs.store->load_texture_font(fontname, texFontFileName)) {
      return false;
    }
  }

  if (largs.is_reload) {
    mark_absent_stored_resources_stale<gl::texture_font>(
      largs.store->texture_fonts, present, largs.parent_filename);
  }

  return true;
}

}