#ifndef REND_SHADER_SOURCE_LOADER_H_
#define REND_SHADER_SOURCE_LOADER_H_

#include "engine/ext.h"
#include "engine/structs.h"

namespace rend {

structs::string
load_shader_source_with_includes(const char* shader_file_path);

// preamble: what the platform's compiler needs before the source (its version,
// precisions)
structs::string
build_shader_compile_source(
  const char* shader_file_path,
  const structs::hashmap<structs::string, structs::string>& compile_defines,
  bool editor_mode,
  const char* preamble);

}

#endif