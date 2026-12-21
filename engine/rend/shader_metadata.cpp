#include <engine/rend/shader_metadata.h>

#include "engine/data/json/jsmnpp.h"
#include "engine/platf.h"

namespace rend {

static structs::string s_shader_data_dir;

static const data::json::value*
json_field(const data::json::object& obj, const char* key)
{
  const data::json::value* val = obj.map()[key];
  if (val == NULL || val->type() == data::json::value::TYPE_NIL) {
    return NULL;
  }
  return val;
}

void
set_shader_data_dir(const char* data_dir)
{
  if (data_dir == NULL) {
    s_shader_data_dir = structs::string();
    return;
  }
  s_shader_data_dir = structs::string(data_dir);
}

const char*
shader_data_dir()
{
  return s_shader_data_dir.is_empty() ? NULL : s_shader_data_dir.cstr();
}

bool
shader_metadata::load_from_json(const char* path)
{
  uniforms.clear();
  program_name = path;

  if (path == NULL || !platf::fileExists(path)) {
    return false;
  }

  platf::file_ifc* file = platf::openFile(path, "r");
  if (file == NULL) {
    return false;
  }

  data::json::object* root = NULL;
  data::json::parse_file(file, root);
  delete file;
  if (root == NULL) {
    return false;
  }

  const data::json::value* uniformsVal = json_field(*root, "uniforms");
  if (uniformsVal != NULL && uniformsVal->type() == data::json::value::TYPE_ARRAY) {
    const data::json::array& arr = uniformsVal->unwrap<data::json::array>();
    for (_size i = 0; i < arr.size(); ++i) {
      const data::json::value& entry = arr[i];
      if (entry.type() != data::json::value::TYPE_OBJECT) {
        continue;
      }
      const data::json::object& obj = entry.unwrap<data::json::object>();
      shader_uniform_slot slot;
      slot.register_index = -1;
      slot.texture_unit = -1;

      const data::json::value* nameVal = json_field(obj, "name");
      if (nameVal != NULL) {
        slot.name = nameVal->as_string();
      }
      const data::json::value* typeVal = json_field(obj, "type");
      if (typeVal != NULL) {
        slot.type = typeVal->as_string();
      }
      const data::json::value* regVal = json_field(obj, "register");
      if (regVal != NULL) {
        slot.register_index = (int32)regVal->unwrap<data::json::number>();
      }
      const data::json::value* unitVal = json_field(obj, "texture_unit");
      if (unitVal != NULL) {
        slot.texture_unit = (int32)unitVal->unwrap<data::json::number>();
      }
      uniforms.push_back(slot);
    }
  }

  delete root;
  return true;
}

bool
shader_metadata::load_from_program_json(const char* program_name)
{
  if (program_name == NULL) {
    return false;
  }

  structs::string path = s_shader_data_dir + structs::string("shaders/metadata/") +
                         structs::string(program_name) + ".json";
  return load_from_json(path.cstr());
}

int32
shader_metadata::find_uniform_register(const char* name) const
{
  for (_size i = 0; i < uniforms.size(); ++i) {
    if (uniforms[i].name == name) {
      return uniforms[i].register_index;
    }
  }
  return -1;
}

int32
shader_metadata::find_texture_unit(const char* name) const
{
  for (_size i = 0; i < uniforms.size(); ++i) {
    if (uniforms[i].name == name) {
      return uniforms[i].texture_unit;
    }
  }
  return -1;
}

}
