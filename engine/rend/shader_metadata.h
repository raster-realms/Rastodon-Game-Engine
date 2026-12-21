#ifndef REND_SHADER_METADATA_H_
#define REND_SHADER_METADATA_H_

#include "engine/ext.h"
#include "engine/structs.h"

namespace rend {

struct shader_uniform_slot
{
  structs::string name;
  structs::string type;
  int32 register_index;
  int32 texture_unit;
};

void set_shader_data_dir(const char* data_dir);
const char* shader_data_dir();

inline void set_shader_metadata_data_dir(const char* data_dir)
{
  set_shader_data_dir(data_dir);
}

struct shader_metadata
{
  structs::string program_name;
  structs::list<shader_uniform_slot> uniforms;

  bool load_from_json(const char* path);
  bool load_from_program_json(const char* program_name);
  int32 find_uniform_register(const char* name) const;
  int32 find_texture_unit(const char* name) const;
};

}

#endif
