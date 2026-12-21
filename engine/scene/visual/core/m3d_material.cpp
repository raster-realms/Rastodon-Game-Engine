#include "./m3d_material.h"
#include "./material.h"

namespace scene {
namespace visual {

static float
has_map(const material* mat, const char* key)
{
  return mat->vars.uniforms_texmap.find_index(key) != cNPOS ? 1.0f : 0.0f;
}

static void
default_float(material* mat, const char* key, float val)
{
  if (mat->vars.uniforms_float.find_index(key) == cNPOS) {
    mat->vars.set_float(key, val);
  }
}

static void
default_vec3(material* mat, const char* key, math::vec3 val)
{
  if (mat->vars.uniforms_vec3.find_index(key) == cNPOS) {
    mat->vars.set_vec3(key, val);
  }
}

static void
default_vec4(material* mat, const char* key, math::vec4 val)
{
  if (mat->vars.uniforms_vec4.find_index(key) == cNPOS) {
    mat->vars.set_vec4(key, val);
  }
}

void
complete_m3d_material(material* mat)
{
  if (mat == NULL || mat->get_shader() == NULL ||
      !(mat->get_shader()->name == "m3d")) {
    return;
  }
  math::vec4 maps(has_map(mat, "map_D"), has_map(mat, "map_Ke"), has_map(mat, "map_N"), has_map(mat, "map_Km"));
  math::vec4 pbr(has_map(mat, "map_Pr"), has_map(mat, "map_Pm"), 0.0f, 0.0f);
  mat->vars.set_vec4("m3d_maps", maps);
  mat->vars.set_vec4("m3d_maps_pbr", pbr);

  default_vec3(mat, "offset0", math::vec3(0.0f, 0.0f, 0.0f));
  default_vec3(mat, "scale0", math::vec3(1.0f, 1.0f, 1.0f));
  default_vec4(mat, "Kd", math::vec4(1.0f, 1.0f, 1.0f, 1.0f));
  default_vec4(mat, "Ke", math::vec4(0.0f, 0.0f, 0.0f, 1.0f));
  default_float(mat, "Km", 1.0f);
  default_float(mat, "d", 1.0f);
  default_float(mat, "Pr", 0.5f);
  default_float(mat, "Pm", 0.0f);
}

}
}
